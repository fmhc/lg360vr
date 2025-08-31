/*
 * LG 360 VR Video Player
 * Plays 360° videos with proper stereoscopic rendering for the LG 360 VR
 * 
 * Features:
 * - OpenHMD integration for head tracking
 * - FFmpeg for video decoding
 * - OpenGL for stereoscopic rendering
 * - Support for equirectangular 360° videos
 * - YouTube video support via yt-dlp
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

// OpenGL resources
static GLuint shader_program = 0;
static GLuint vao = 0;
static GLuint vbo = 0;
static GLuint texture = 0;

// Sphere geometry for 360° rendering
static float sphere_vertices[10000 * 5]; // positions + texture coords
static int sphere_vertex_count = 0;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
}

void error_callback(int error, const char* description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

// Generate sphere geometry for 360° video
void generate_sphere_geometry() {
    const int rings = 50;
    const int sectors = 50;
    const float radius = 1.0f;
    
    sphere_vertex_count = 0;
    
    for (int r = 0; r <= rings; r++) {
        for (int s = 0; s <= sectors; s++) {
            float y = sin(-M_PI / 2 + M_PI * r / rings);
            float x = cos(2 * M_PI * s / sectors) * sin(M_PI * r / rings);
            float z = sin(2 * M_PI * s / sectors) * sin(M_PI * r / rings);
            
            float u = (float)s / sectors;
            float v = (float)r / rings;
            
            // Position
            sphere_vertices[sphere_vertex_count * 5 + 0] = x * radius;
            sphere_vertices[sphere_vertex_count * 5 + 1] = y * radius;
            sphere_vertices[sphere_vertex_count * 5 + 2] = z * radius;
            
            // Texture coordinates
            sphere_vertices[sphere_vertex_count * 5 + 3] = u;
            sphere_vertices[sphere_vertex_count * 5 + 4] = v;
            
            sphere_vertex_count++;
        }
    }
    
    printf("Generated sphere with %d vertices\n", sphere_vertex_count);
}

// Vertex shader for 360° rendering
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

// Fragment shader for 360° rendering
const char* fragment_shader_source = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec2 TexCoord;\n"
    "uniform sampler2D videoTexture;\n"
    "uniform float eyeOffset;\n"
    "void main() {\n"
    "    vec2 texCoord = TexCoord;\n"
    "    texCoord.x = texCoord.x * 0.5 + eyeOffset;\n"  // Side-by-side stereo
    "    FragColor = texture(videoTexture, texCoord);\n"
    "}\0";

GLuint compile_shader(const char* source, GLenum type) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    
    int success;
    char info_log[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, info_log);
        fprintf(stderr, "Shader compilation failed: %s\n", info_log);
        return 0;
    }
    
    return shader;
}

int init_opengl() {
    // Compile shaders
    GLuint vertex_shader = compile_shader(vertex_shader_source, GL_VERTEX_SHADER);
    GLuint fragment_shader = compile_shader(fragment_shader_source, GL_FRAGMENT_SHADER);
    
    if (!vertex_shader || !fragment_shader) {
        return 0;
    }
    
    // Create shader program
    shader_program = glCreateProgram();
    glAttachShader(shader_program, vertex_shader);
    glAttachShader(shader_program, fragment_shader);
    glLinkProgram(shader_program);
    
    int success;
    char info_log[512];
    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shader_program, 512, NULL, info_log);
        fprintf(stderr, "Shader program linking failed: %s\n", info_log);
        return 0;
    }
    
    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);
    
    // Generate sphere geometry
    generate_sphere_geometry();
    
    // Create VAO and VBO
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sphere_vertex_count * 5 * sizeof(float), sphere_vertices, GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    // Create texture
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glEnable(GL_DEPTH_TEST);
    
    return 1;
}

int init_video(const char* filename) {
    // Initialize FFmpeg (av_register_all() not needed in newer versions)
    avformat_network_init();
    
    // Open video file
    if (avformat_open_input(&format_ctx, filename, NULL, NULL) != 0) {
        fprintf(stderr, "Could not open video file: %s\n", filename);
        return 0;
    }
    
    // Find stream info
    if (avformat_find_stream_info(format_ctx, NULL) < 0) {
        fprintf(stderr, "Could not find stream information\n");
        return 0;
    }
    
    // Find video stream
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
    
    // Get codec
    AVCodecParameters* codec_params = format_ctx->streams[video_stream_index]->codecpar;
    const AVCodec* codec = avcodec_find_decoder(codec_params->codec_id);
    if (!codec) {
        fprintf(stderr, "Unsupported codec\n");
        return 0;
    }
    
    // Create codec context
    codec_ctx = avcodec_alloc_context3(codec);
    if (avcodec_parameters_to_context(codec_ctx, codec_params) < 0) {
        fprintf(stderr, "Could not copy codec parameters\n");
        return 0;
    }
    
    // Open codec
    if (avcodec_open2(codec_ctx, codec, NULL) < 0) {
        fprintf(stderr, "Could not open codec\n");
        return 0;
    }
    
    // Allocate frames
    frame = av_frame_alloc();
    rgb_frame = av_frame_alloc();
    
    // Setup RGB frame
    rgb_frame->format = AV_PIX_FMT_RGB24;
    rgb_frame->width = codec_ctx->width;
    rgb_frame->height = codec_ctx->height;
    av_frame_get_buffer(rgb_frame, 32);
    
    // Setup scaling context
    sws_ctx = sws_getContext(
        codec_ctx->width, codec_ctx->height, codec_ctx->pix_fmt,
        codec_ctx->width, codec_ctx->height, AV_PIX_FMT_RGB24,
        SWS_BILINEAR, NULL, NULL, NULL
    );
    
    printf("Video initialized: %dx%d\n", codec_ctx->width, codec_ctx->height);
    return 1;
}

int init_hmd() {
    hmd_ctx = ohmd_ctx_create();
    if (!hmd_ctx) {
        fprintf(stderr, "Failed to create OpenHMD context\n");
        return 0;
    }
    
    int device_count = ohmd_ctx_probe(hmd_ctx);
    if (device_count == 0) {
        fprintf(stderr, "No HMD devices found\n");
        return 0;
    }
    
    hmd_device = ohmd_list_open_device(hmd_ctx, 0);
    if (!hmd_device) {
        fprintf(stderr, "Failed to open HMD device\n");
        return 0;
    }
    
    printf("HMD initialized successfully\n");
    return 1;
}

void render_eye(int eye) {
    // Set viewport for eye (left = 0, right = 1)
    glViewport(eye * EYE_WIDTH, 0, EYE_WIDTH, EYE_HEIGHT);
    
    // Get HMD matrices
    float view_matrix[16];
    float proj_matrix[16];
    
    if (eye == 0) {
        ohmd_device_getf(hmd_device, OHMD_LEFT_EYE_GL_MODELVIEW_MATRIX, view_matrix);
        ohmd_device_getf(hmd_device, OHMD_LEFT_EYE_GL_PROJECTION_MATRIX, proj_matrix);
    } else {
        ohmd_device_getf(hmd_device, OHMD_RIGHT_EYE_GL_MODELVIEW_MATRIX, view_matrix);
        ohmd_device_getf(hmd_device, OHMD_RIGHT_EYE_GL_PROJECTION_MATRIX, proj_matrix);
    }
    
    // Use shader program
    glUseProgram(shader_program);
    
    // Set uniforms
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "view"), 1, GL_FALSE, view_matrix);
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "projection"), 1, GL_FALSE, proj_matrix);
    glUniform1f(glGetUniformLocation(shader_program, "eyeOffset"), eye * 0.5f);
    
    // Bind texture and VAO
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(vao);
    
    // Draw sphere
    glDrawArrays(GL_TRIANGLES, 0, sphere_vertex_count);
}

void render_frame() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Update HMD
    ohmd_ctx_update(hmd_ctx);
    
    // Render both eyes
    render_eye(0); // Left eye
    render_eye(1); // Right eye
    
    glfwSwapBuffers(window);
}

void* video_thread(void* arg) {
    (void)arg;
    
    AVPacket packet;
    
    while (running) {
        if (av_read_frame(format_ctx, &packet) >= 0) {
            if (packet.stream_index == video_stream_index) {
                // Decode video frame
                int ret = avcodec_send_packet(codec_ctx, &packet);
                if (ret < 0) continue;
                
                ret = avcodec_receive_frame(codec_ctx, frame);
                if (ret < 0) continue;
                
                // Convert to RGB
                sws_scale(sws_ctx, (const uint8_t* const*)frame->data, frame->linesize,
                         0, codec_ctx->height, rgb_frame->data, rgb_frame->linesize);
                
                // Update texture
                glBindTexture(GL_TEXTURE_2D, texture);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, codec_ctx->width, codec_ctx->height,
                           0, GL_RGB, GL_UNSIGNED_BYTE, rgb_frame->data[0]);
            }
            av_packet_unref(&packet);
        } else {
            // End of file, loop back
            av_seek_frame(format_ctx, video_stream_index, 0, AVSEEK_FLAG_BACKWARD);
        }
        
        usleep(33333); // ~30 FPS
    }
    
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("LG 360 VR Video Player\n");
        printf("Usage: %s <video_file_or_youtube_url>\n", argv[0]);
        printf("\nExamples:\n");
        printf("  %s video.mp4\n", argv[0]);
        printf("  %s 'https://www.youtube.com/watch?v=VIDEO_ID'\n", argv[0]);
        printf("\nFor YouTube videos, make sure yt-dlp is installed:\n");
        printf("  pip install yt-dlp\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("LG 360 VR Video Player\n");
    printf("======================\n");
    
    // Initialize GLFW
    glfwSetErrorCallback(error_callback);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    // Create window (this will be the output to the HMD)
    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "LG 360 VR Player", NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(window);
    
    // Initialize GLEW
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return 1;
    }
    
    // Initialize components
    if (!init_hmd()) {
        fprintf(stderr, "Failed to initialize HMD\n");
        return 1;
    }
    
    if (!init_opengl()) {
        fprintf(stderr, "Failed to initialize OpenGL\n");
        return 1;
    }
    
    // Handle YouTube URLs
    char video_path[1024];
    if (strstr(argv[1], "youtube.com") || strstr(argv[1], "youtu.be")) {
        printf("Downloading YouTube video...\n");
        snprintf(video_path, sizeof(video_path), "/tmp/lg360vr_video.%%(ext)s");
        
        char cmd[2048];
        snprintf(cmd, sizeof(cmd), "/usr/local/bin/yt-dlp -f 'best[height<=1080]' -o '%s' '%s'", video_path, argv[1]);
        
        if (system(cmd) != 0) {
            fprintf(stderr, "Failed to download YouTube video. Make sure yt-dlp is installed.\n");
            return 1;
        }
        
        // Find the actual downloaded file
        int ret = system("ls /tmp/lg360vr_video.* | head -1 > /tmp/lg360vr_actual_path.txt");
        (void)ret; // Suppress unused warning
        FILE* f = fopen("/tmp/lg360vr_actual_path.txt", "r");
        if (f) {
            char* result = fgets(video_path, sizeof(video_path), f);
            (void)result; // Suppress unused warning
            fclose(f);
            // Remove newline
            video_path[strcspn(video_path, "\n")] = 0;
        }
    } else {
        strcpy(video_path, argv[1]);
    }
    
    if (!init_video(video_path)) {
        fprintf(stderr, "Failed to initialize video\n");
        return 1;
    }
    
    printf("Starting video playback...\n");
    printf("Move your head to look around!\n");
    printf("Press Ctrl+C or close window to exit\n");
    
    // Start video decoding thread
    pthread_t video_thread_id;
    pthread_create(&video_thread_id, NULL, video_thread, NULL);
    
    // Main render loop
    while (!glfwWindowShouldClose(window) && running) {
        glfwPollEvents();
        render_frame();
    }
    
    // Cleanup
    running = 0;
    pthread_join(video_thread_id, NULL);
    
    if (hmd_device) ohmd_close_device(hmd_device);
    if (hmd_ctx) ohmd_ctx_destroy(hmd_ctx);
    
    glfwTerminate();
    
    printf("Video player closed\n");
    return 0;
}
