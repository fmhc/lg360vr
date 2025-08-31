/*
 * LG 360 VR Video Player - Working Version
 * Properly targets VR headset display using correct monitor positioning
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <signal.h>
#include <pthread.h>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <openhmd.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>

// Configuration
#define WINDOW_WIDTH 1440
#define WINDOW_HEIGHT 960
#define EYE_WIDTH (WINDOW_WIDTH / 2)
#define EYE_HEIGHT WINDOW_HEIGHT

// Global state
static volatile int running = 1;
static volatile int paused = 0;
static GLFWwindow* window = NULL;
static ohmd_context* hmd_ctx = NULL;
static ohmd_device* hmd_device = NULL;

// Video decoding
static AVFormatContext* format_ctx = NULL;
static AVCodecContext* codec_ctx = NULL;
static AVFrame* frame = NULL;
static AVFrame* rgb_frame = NULL;
static struct SwsContext* sws_ctx = NULL;
static int video_stream_index = -1;
static pthread_mutex_t texture_mutex = PTHREAD_MUTEX_INITIALIZER;

// OpenGL resources
static GLuint shader_program = 0;
static GLuint vao = 0;
static GLuint vbo = 0;
static GLuint ebo = 0;
static GLuint texture = 0;

// Sphere geometry
static float* sphere_vertices = NULL;
static unsigned int* sphere_indices = NULL;
static int sphere_vertex_count = 0;
static int sphere_index_count = 0;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    (void)window; (void)scancode; (void)mods;
    
    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_ESCAPE:
            case GLFW_KEY_Q:
                running = 0;
                break;
            case GLFW_KEY_SPACE:
                paused = !paused;
                printf("Video %s\n", paused ? "paused" : "resumed");
                break;
        }
    }
}

// Generate sphere geometry
void generate_sphere_geometry() {
    const int rings = 40;
    const int sectors = 40;
    const float radius = 1.0f;
    
    sphere_vertex_count = (rings + 1) * (sectors + 1);
    sphere_index_count = rings * sectors * 6;
    
    sphere_vertices = malloc(sphere_vertex_count * 5 * sizeof(float));
    sphere_indices = malloc(sphere_index_count * sizeof(unsigned int));
    
    // Generate vertices
    int vertex_idx = 0;
    for (int r = 0; r <= rings; r++) {
        for (int s = 0; s <= sectors; s++) {
            float theta = M_PI * r / rings;
            float phi = 2.0f * M_PI * s / sectors;
            
            float x = radius * sin(theta) * cos(phi);
            float y = radius * cos(theta);
            float z = radius * sin(theta) * sin(phi);
            
            float u = (float)s / sectors;
            float v = (float)r / rings;
            
            sphere_vertices[vertex_idx * 5 + 0] = x;
            sphere_vertices[vertex_idx * 5 + 1] = y;
            sphere_vertices[vertex_idx * 5 + 2] = z;
            sphere_vertices[vertex_idx * 5 + 3] = u;
            sphere_vertices[vertex_idx * 5 + 4] = v;
            
            vertex_idx++;
        }
    }
    
    // Generate indices
    int index_idx = 0;
    for (int r = 0; r < rings; r++) {
        for (int s = 0; s < sectors; s++) {
            int current = r * (sectors + 1) + s;
            int next = current + sectors + 1;
            
            sphere_indices[index_idx++] = current;
            sphere_indices[index_idx++] = next;
            sphere_indices[index_idx++] = current + 1;
            
            sphere_indices[index_idx++] = current + 1;
            sphere_indices[index_idx++] = next;
            sphere_indices[index_idx++] = next + 1;
        }
    }
    
    printf("Generated sphere: %d vertices, %d indices\n", sphere_vertex_count, sphere_index_count);
}

// Vertex shader
const char* vertex_shader_source = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec2 aTexCoord;\n"
    "out vec2 TexCoord;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "void main() {\n"
    "    gl_Position = projection * view * vec4(aPos, 1.0);\n"
    "    TexCoord = aTexCoord;\n"
    "}\0";

// Fragment shader
const char* fragment_shader_source = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec2 TexCoord;\n"
    "uniform sampler2D videoTexture;\n"
    "uniform float eyeOffset;\n"
    "void main() {\n"
    "    vec2 texCoord = TexCoord;\n"
    "    texCoord.x = texCoord.x * 0.5 + eyeOffset;\n"
    "    FragColor = texture(videoTexture, texCoord);\n"
    "}\0";

GLuint compile_shader(const char* source, GLenum type) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    
    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char info_log[512];
        glGetShaderInfoLog(shader, 512, NULL, info_log);
        fprintf(stderr, "Shader compilation failed: %s\n", info_log);
        return 0;
    }
    
    return shader;
}

int init_opengl() {
    GLuint vertex_shader = compile_shader(vertex_shader_source, GL_VERTEX_SHADER);
    GLuint fragment_shader = compile_shader(fragment_shader_source, GL_FRAGMENT_SHADER);
    
    if (!vertex_shader || !fragment_shader) return 0;
    
    shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);
    
    int success;
    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (!success) {
        char info_log[512];
        glGetProgramInfoLog(shader_program, 512, NULL, info_log);
        fprintf(stderr, "Shader program linking failed: %s\n", info_log);
        return 0;
    }
    
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    
    generate_sphere_geometry();
    
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    
    glBindVertexArray(vao);
    
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sphere_vertex_count * 5 * sizeof(float), 
                 sphere_vertices, GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphere_index_count * sizeof(unsigned int), 
                 sphere_indices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    return 1;
}

int init_video(const char* filename) {
    avformat_network_init();
    
    if (avformat_open_input(&format_ctx, filename, NULL, NULL) != 0) {
        fprintf(stderr, "Could not open video file: %s\n", filename);
        return 0;
    }
    
    if (avformat_find_stream_info(format_ctx, NULL) < 0) {
        fprintf(stderr, "Could not find stream information\n");
        return 0;
    }
    
    for (unsigned int i = 0; i < format_ctx->nb_streams; i++) {
        if (format_ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            video_stream_index = i;
            break;
        }
    }
    
    if (video_stream_index == -1) {
        fprintf(stderr, "Could not find video stream\n");
        return 0;
    }
    
    AVCodecParameters* codec_params = format_ctx->streams[video_stream_index]->codecpar;
    const AVCodec* codec = avcodec_find_decoder(codec_params->codec_id);
    if (!codec) {
        fprintf(stderr, "Unsupported codec\n");
        return 0;
    }
    
    codec_ctx = avcodec_alloc_context3(codec);
    if (avcodec_parameters_to_context(codec_ctx, codec_params) < 0) {
        fprintf(stderr, "Could not copy codec parameters\n");
        return 0;
    }
    
    if (avcodec_open2(codec_ctx, codec, NULL) < 0) {
        fprintf(stderr, "Could not open codec\n");
        return 0;
    }
    
    frame = av_frame_alloc();
    rgb_frame = av_frame_alloc();
    
    rgb_frame->format = AV_PIX_FMT_RGB24;
    rgb_frame->width = codec_ctx->width;
    rgb_frame->height = codec_ctx->height;
    av_frame_get_buffer(rgb_frame, 32);
    
    sws_ctx = sws_getContext(
        codec_ctx->width, codec_ctx->height, codec_ctx->pix_fmt,
        codec_ctx->width, codec_ctx->height, AV_PIX_FMT_RGB24,
        SWS_BILINEAR, NULL, NULL, NULL
    );
    
    printf("Video initialized: %dx%d, codec: %s\n", 
           codec_ctx->width, codec_ctx->height, codec->name);
    return 1;
}

int init_hmd() {
    hmd_ctx = ohmd_ctx_create();
    if (!hmd_ctx) {
        printf("Warning: OpenHMD not available - using default view\n");
        return 0;
    }
    
    int device_count = ohmd_ctx_probe(hmd_ctx);
    if (device_count == 0) {
        printf("Warning: No HMD devices found - using default view\n");
        return 0;
    }
    
    hmd_device = ohmd_list_open_device(hmd_ctx, 0);
    if (!hmd_device) {
        printf("Warning: Failed to open HMD device - using default view\n");
        return 0;
    }
    
    printf("HMD initialized successfully - head tracking enabled\n");
    return 1;
}

void render_eye(int eye) {
    glViewport(eye * EYE_WIDTH, 0, EYE_WIDTH, EYE_HEIGHT);
    
    float view_matrix[16];
    float proj_matrix[16];
    
    if (hmd_device) {
        if (eye == 0) {
            ohmd_device_getf(hmd_device, OHMD_LEFT_EYE_GL_MODELVIEW_MATRIX, view_matrix);
            ohmd_device_getf(hmd_device, OHMD_LEFT_EYE_GL_PROJECTION_MATRIX, proj_matrix);
        } else {
            ohmd_device_getf(hmd_device, OHMD_RIGHT_EYE_GL_MODELVIEW_MATRIX, view_matrix);
            ohmd_device_getf(hmd_device, OHMD_RIGHT_EYE_GL_PROJECTION_MATRIX, proj_matrix);
        }
    } else {
        // Default matrices
        memset(view_matrix, 0, sizeof(view_matrix));
        view_matrix[0] = view_matrix[5] = view_matrix[10] = view_matrix[15] = 1.0f;
        
        float fov = 90.0f * M_PI / 180.0f;
        float aspect = (float)EYE_WIDTH / EYE_HEIGHT;
        float near_plane = 0.1f;
        float far_plane = 100.0f;
        
        memset(proj_matrix, 0, sizeof(proj_matrix));
        proj_matrix[0] = 1.0f / (aspect * tan(fov / 2.0f));
        proj_matrix[5] = 1.0f / tan(fov / 2.0f);
        proj_matrix[10] = -(far_plane + near_plane) / (far_plane - near_plane);
        proj_matrix[11] = -1.0f;
        proj_matrix[14] = -(2.0f * far_plane * near_plane) / (far_plane - near_plane);
    }
    
    glUseProgram(shader_program);
    
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "view"), 1, GL_FALSE, view_matrix);
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "projection"), 1, GL_FALSE, proj_matrix);
    glUniform1f(glGetUniformLocation(shader_program, "eyeOffset"), eye * 0.5f);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(vao);
    
    glDrawElements(GL_TRIANGLES, sphere_index_count, GL_UNSIGNED_INT, 0);
}

void render_frame() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    if (hmd_ctx) {
        ohmd_ctx_update(hmd_ctx);
    }
    
    render_eye(0); // Left eye
    render_eye(1); // Right eye
    
    glfwSwapBuffers(window);
}

void* video_thread(void* arg) {
    (void)arg;
    
    AVPacket packet;
    
    while (running) {
        if (paused) {
            usleep(16667);
            continue;
        }
        
        if (av_read_frame(format_ctx, &packet) >= 0) {
            if (packet.stream_index == video_stream_index) {
                int ret = avcodec_send_packet(codec_ctx, &packet);
                if (ret < 0) {
                    av_packet_unref(&packet);
                    continue;
                }
                
                ret = avcodec_receive_frame(codec_ctx, frame);
                if (ret < 0) {
                    av_packet_unref(&packet);
                    continue;
                }
                
                sws_scale(sws_ctx, (const uint8_t* const*)frame->data, frame->linesize,
                         0, codec_ctx->height, rgb_frame->data, rgb_frame->linesize);
                
                pthread_mutex_lock(&texture_mutex);
                glBindTexture(GL_TEXTURE_2D, texture);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, codec_ctx->width, codec_ctx->height,
                           0, GL_RGB, GL_UNSIGNED_BYTE, rgb_frame->data[0]);
                pthread_mutex_unlock(&texture_mutex);
            }
            av_packet_unref(&packet);
        } else {
            av_seek_frame(format_ctx, video_stream_index, 0, AVSEEK_FLAG_BACKWARD);
        }
        
        usleep(33333); // ~30 FPS
    }
    
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("LG 360 VR Video Player - Working Version\n");
        printf("Usage: %s <video_file>\n", argv[0]);
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("LG 360 VR Video Player - Working Version\n");
    printf("=========================================\n");
    
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    // Get monitors and find VR display
    int monitor_count;
    GLFWmonitor** monitors = glfwGetMonitors(&monitor_count);
    
    printf("Found %d monitors:\n", monitor_count);
    GLFWmonitor* vr_monitor = NULL;
    
    for (int i = 0; i < monitor_count; i++) {
        const char* name = glfwGetMonitorName(monitors[i]);
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        int xpos, ypos;
        glfwGetMonitorPos(monitors[i], &xpos, &ypos);
        printf("  %d: %s (%dx%d) at (%d,%d)\n", i, name, mode->width, mode->height, xpos, ypos);
        
        // Look for VR display (1440x960 resolution is the key identifier)
        if (mode->width == 1440 && mode->height == 960) {
            vr_monitor = monitors[i];
            printf("  -> Selected as VR display (correct resolution)\n");
        } else if (strstr(name, "DP-") && !vr_monitor) {
            // Fallback: use DisplayPort device if no 1440x960 found
            printf("  -> DisplayPort device (potential VR)\n");
        } else {
            printf("  -> Laptop screen\n");
        }
    }
    
    if (!vr_monitor && monitor_count > 1) {
        vr_monitor = monitors[1]; // Use second monitor
        printf("Using secondary monitor as VR display\n");
    }
    
    if (!vr_monitor) {
        fprintf(stderr, "No VR display found\n");
        glfwTerminate();
        return 1;
    }
    
    const GLFWvidmode* vr_mode = glfwGetVideoMode(vr_monitor);
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    // Create fullscreen window on VR monitor
    window = glfwCreateWindow(vr_mode->width, vr_mode->height, 
                             "LG 360 VR Player", vr_monitor, NULL);
    
    if (!window) {
        fprintf(stderr, "Failed to create window on VR display\n");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSwapInterval(0);
    
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return 1;
    }
    
    printf("OpenGL Version: %s\n", glGetString(GL_VERSION));
    printf("Window created on VR display: %dx%d\n", vr_mode->width, vr_mode->height);
    
    init_hmd();
    
    if (!init_opengl()) {
        fprintf(stderr, "Failed to initialize OpenGL\n");
        return 1;
    }
    
    if (!init_video(argv[1])) {
        fprintf(stderr, "Failed to initialize video\n");
        return 1;
    }
    
    printf("Starting VR video playback on headset...\n");
    printf("Controls: SPACE=pause, ESC/Q=quit\n");
    
    pthread_t video_thread_id;
    pthread_create(&video_thread_id, NULL, video_thread, NULL);
    
    while (!glfwWindowShouldClose(window) && running) {
        glfwPollEvents();
        render_frame();
    }
    
    running = 0;
    pthread_join(video_thread_id, NULL);
    
    // Cleanup
    free(sphere_vertices);
    free(sphere_indices);
    
    if (sws_ctx) sws_freeContext(sws_ctx);
    if (rgb_frame) av_frame_free(&rgb_frame);
    if (frame) av_frame_free(&frame);
    if (codec_ctx) avcodec_free_context(&codec_ctx);
    if (format_ctx) avformat_close_input(&format_ctx);
    
    if (hmd_device) ohmd_close_device(hmd_device);
    if (hmd_ctx) ohmd_ctx_destroy(hmd_ctx);
    
    glfwTerminate();
    
    printf("VR video player closed\n");
    return 0;
}
