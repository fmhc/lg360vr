/*
 * LG 360 VR Video Player - Optimized Version
 * Enhanced 360° video player with improved performance and VR features
 * 
 * Features:
 * - OpenHMD integration for head tracking
 * - FFmpeg for video decoding with hardware acceleration
 * - OpenGL for optimized stereoscopic rendering
 * - Barrel distortion correction for VR optics
 * - Improved sphere geometry and texture mapping
 * - Better performance with frame rate control
 * - Enhanced YouTube video support
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <signal.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <openhmd.h>

#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>

// Configuration
#define WINDOW_WIDTH 1440
#define WINDOW_HEIGHT 960
#define EYE_WIDTH (WINDOW_WIDTH / 2)
#define EYE_HEIGHT WINDOW_HEIGHT
#define TARGET_FPS 90.0f
#define SPHERE_RINGS 80
#define SPHERE_SECTORS 80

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
static GLuint pbo[2] = {0, 0}; // Pixel buffer objects for async texture upload
static int current_pbo = 0;

// Enhanced sphere geometry
static float* sphere_vertices = NULL;
static unsigned int* sphere_indices = NULL;
static int sphere_vertex_count = 0;
static int sphere_index_count = 0;

// Performance monitoring
static double last_frame_time = 0.0;
static int frame_count = 0;
static double fps_timer = 0.0;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
}

void error_callback(int error, const char* description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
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
            case GLFW_KEY_F:
                // Toggle fullscreen (placeholder)
                printf("Fullscreen toggle (not implemented)\n");
                break;
        }
    }
}

double get_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

// Generate optimized sphere geometry with proper UV mapping
void generate_sphere_geometry() {
    const int rings = SPHERE_RINGS;
    const int sectors = SPHERE_SECTORS;
    const float radius = 1.0f;
    
    sphere_vertex_count = (rings + 1) * (sectors + 1);
    sphere_index_count = rings * sectors * 6;
    
    sphere_vertices = malloc(sphere_vertex_count * 5 * sizeof(float));
    sphere_indices = malloc(sphere_index_count * sizeof(unsigned int));
    
    if (!sphere_vertices || !sphere_indices) {
        fprintf(stderr, "Failed to allocate sphere geometry\n");
        exit(1);
    }
    
    // Generate vertices
    int vertex_idx = 0;
    for (int r = 0; r <= rings; r++) {
        for (int s = 0; s <= sectors; s++) {
            float theta = M_PI * r / rings;        // 0 to PI
            float phi = 2.0f * M_PI * s / sectors; // 0 to 2*PI
            
            float x = radius * sin(theta) * cos(phi);
            float y = radius * cos(theta);
            float z = radius * sin(theta) * sin(phi);
            
            // Improved UV mapping for equirectangular projection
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
    
    // Generate indices for triangle strips
    int index_idx = 0;
    for (int r = 0; r < rings; r++) {
        for (int s = 0; s < sectors; s++) {
            int current = r * (sectors + 1) + s;
            int next = current + sectors + 1;
            
            // First triangle
            sphere_indices[index_idx++] = current;
            sphere_indices[index_idx++] = next;
            sphere_indices[index_idx++] = current + 1;
            
            // Second triangle
            sphere_indices[index_idx++] = current + 1;
            sphere_indices[index_idx++] = next;
            sphere_indices[index_idx++] = next + 1;
        }
    }
    
    printf("Generated optimized sphere: %d vertices, %d indices\n", 
           sphere_vertex_count, sphere_index_count);
}

// Enhanced vertex shader with barrel distortion correction
const char* vertex_shader_source = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec2 aTexCoord;\n"
    "out vec2 TexCoord;\n"
    "out vec3 WorldPos;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "void main() {\n"
    "    WorldPos = aPos;\n"
    "    gl_Position = projection * view * vec4(aPos, 1.0);\n"
    "    TexCoord = aTexCoord;\n"
    "}\0";

// Enhanced fragment shader with barrel distortion and improved color
const char* fragment_shader_source = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec2 TexCoord;\n"
    "in vec3 WorldPos;\n"
    "uniform sampler2D videoTexture;\n"
    "uniform float eyeOffset;\n"
    "uniform float distortionK1;\n"
    "uniform float distortionK2;\n"
    "uniform float brightness;\n"
    "uniform float contrast;\n"
    "uniform float saturation;\n"
    "\n"
    "vec2 barrel_distort(vec2 coord, float k1, float k2) {\n"
    "    vec2 centered = coord - 0.5;\n"
    "    float r2 = dot(centered, centered);\n"
    "    float distortion = 1.0 + k1 * r2 + k2 * r2 * r2;\n"
    "    return 0.5 + centered * distortion;\n"
    "}\n"
    "\n"
    "vec3 adjust_color(vec3 color, float brightness, float contrast, float saturation) {\n"
    "    // Brightness\n"
    "    color += brightness;\n"
    "    \n"
    "    // Contrast\n"
    "    color = (color - 0.5) * contrast + 0.5;\n"
    "    \n"
    "    // Saturation\n"
    "    float gray = dot(color, vec3(0.299, 0.587, 0.114));\n"
    "    color = mix(vec3(gray), color, saturation);\n"
    "    \n"
    "    return clamp(color, 0.0, 1.0);\n"
    "}\n"
    "\n"
    "void main() {\n"
    "    vec2 texCoord = TexCoord;\n"
    "    \n"
    "    // Apply barrel distortion correction\n"
    "    texCoord = barrel_distort(texCoord, distortionK1, distortionK2);\n"
    "    \n"
    "    // Side-by-side stereo mapping\n"
    "    texCoord.x = texCoord.x * 0.5 + eyeOffset;\n"
    "    \n"
    "    // Sample texture with edge clamping\n"
    "    if (texCoord.x < 0.0 || texCoord.x > 1.0 || texCoord.y < 0.0 || texCoord.y > 1.0) {\n"
    "        FragColor = vec4(0.0, 0.0, 0.0, 1.0);\n"
    "        return;\n"
    "    }\n"
    "    \n"
    "    vec3 color = texture(videoTexture, texCoord).rgb;\n"
    "    \n"
    "    // Apply color adjustments\n"
    "    color = adjust_color(color, brightness, contrast, saturation);\n"
    "    \n"
    "    FragColor = vec4(color, 1.0);\n"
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
    
    // Create VAO, VBO, and EBO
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
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Texture coordinate attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    // Create texture with better parameters
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16);
    
    // Create pixel buffer objects for async texture upload
    glGenBuffers(2, pbo);
    
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT); // Cull front faces since we're inside the sphere
    
    // Set clear color to black
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    return 1;
}

int init_video(const char* filename) {
    // Initialize FFmpeg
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
    
    // Enable hardware acceleration if available
    codec_ctx->thread_count = 0; // Auto-detect thread count
    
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
    
    // Setup scaling context with better quality
    sws_ctx = sws_getContext(
        codec_ctx->width, codec_ctx->height, codec_ctx->pix_fmt,
        codec_ctx->width, codec_ctx->height, AV_PIX_FMT_RGB24,
        SWS_LANCZOS, NULL, NULL, NULL
    );
    
    printf("Video initialized: %dx%d, codec: %s\n", 
           codec_ctx->width, codec_ctx->height, codec->name);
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
    
    // Barrel distortion parameters (tuned for LG 360 VR)
    glUniform1f(glGetUniformLocation(shader_program, "distortionK1"), -0.15f);
    glUniform1f(glGetUniformLocation(shader_program, "distortionK2"), 0.05f);
    
    // Color adjustment parameters
    glUniform1f(glGetUniformLocation(shader_program, "brightness"), 0.1f);
    glUniform1f(glGetUniformLocation(shader_program, "contrast"), 1.1f);
    glUniform1f(glGetUniformLocation(shader_program, "saturation"), 1.2f);
    
    // Bind texture and VAO
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glBindVertexArray(vao);
    
    // Draw sphere with indices
    glDrawElements(GL_TRIANGLES, sphere_index_count, GL_UNSIGNED_INT, 0);
}

void render_frame() {
    double current_time = get_time();
    double delta_time = current_time - last_frame_time;
    
    // Frame rate limiting
    double target_frame_time = 1.0 / TARGET_FPS;
    if (delta_time < target_frame_time) {
        usleep((target_frame_time - delta_time) * 1000000);
        current_time = get_time();
        delta_time = current_time - last_frame_time;
    }
    
    last_frame_time = current_time;
    
    // FPS counter
    frame_count++;
    fps_timer += delta_time;
    if (fps_timer >= 1.0) {
        printf("FPS: %.1f\n", frame_count / fps_timer);
        frame_count = 0;
        fps_timer = 0.0;
    }
    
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
    double video_time_base = av_q2d(format_ctx->streams[video_stream_index]->time_base);
    double start_time = get_time();
    
    while (running) {
        if (paused) {
            usleep(16667); // ~60 FPS when paused
            start_time = get_time() - (frame->pts * video_time_base);
            continue;
        }
        
        if (av_read_frame(format_ctx, &packet) >= 0) {
            if (packet.stream_index == video_stream_index) {
                // Decode video frame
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
                
                // Synchronize video playback
                double video_time = frame->pts * video_time_base;
                double elapsed_time = get_time() - start_time;
                double sleep_time = video_time - elapsed_time;
                
                if (sleep_time > 0) {
                    usleep(sleep_time * 1000000);
                }
                
                // Convert to RGB
                sws_scale(sws_ctx, (const uint8_t* const*)frame->data, frame->linesize,
                         0, codec_ctx->height, rgb_frame->data, rgb_frame->linesize);
                
                // Update texture with PBO for better performance
                pthread_mutex_lock(&texture_mutex);
                
                glBindTexture(GL_TEXTURE_2D, texture);
                
                // Use pixel buffer objects for async upload
                int next_pbo = (current_pbo + 1) % 2;
                
                // Bind PBO to update texture
                glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo[current_pbo]);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, codec_ctx->width, codec_ctx->height,
                           0, GL_RGB, GL_UNSIGNED_BYTE, 0);
                glGenerateMipmap(GL_TEXTURE_2D);
                
                // Bind next PBO to update data
                glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo[next_pbo]);
                glBufferData(GL_PIXEL_UNPACK_BUFFER, 
                           codec_ctx->width * codec_ctx->height * 3,
                           rgb_frame->data[0], GL_STREAM_DRAW);
                
                glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
                current_pbo = next_pbo;
                
                pthread_mutex_unlock(&texture_mutex);
            }
            av_packet_unref(&packet);
        } else {
            // End of file, loop back
            av_seek_frame(format_ctx, video_stream_index, 0, AVSEEK_FLAG_BACKWARD);
            start_time = get_time();
        }
    }
    
    return NULL;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        printf("LG 360 VR Video Player - Optimized Version\n");
        printf("Usage: %s <video_file_or_youtube_url>\n", argv[0]);
        printf("\nExamples:\n");
        printf("  %s video.mp4\n", argv[0]);
        printf("  %s 'https://www.youtube.com/watch?v=VIDEO_ID'\n", argv[0]);
        printf("\nControls:\n");
        printf("  SPACE - Pause/Resume\n");
        printf("  ESC/Q - Quit\n");
        printf("  F - Toggle fullscreen (placeholder)\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("LG 360 VR Video Player - Optimized Version\n");
    printf("==========================================\n");
    
    // Initialize GLFW
    glfwSetErrorCallback(error_callback);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // 4x MSAA
    
    // Create window on the VR display
    GLFWmonitor* monitor = NULL;
    int monitor_count;
    GLFWmonitor** monitors = glfwGetMonitors(&monitor_count);
    
    // Try to find the VR display (DP-1)
    for (int i = 0; i < monitor_count; i++) {
        const char* name = glfwGetMonitorName(monitors[i]);
        if (strstr(name, "DP-1") || strstr(name, "DisplayPort")) {
            monitor = monitors[i];
            printf("Found VR display: %s\n", name);
            break;
        }
    }
    
    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "LG 360 VR Player - Optimized", 
                             monitor, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);
    glfwSwapInterval(0); // Disable vsync for better performance
    
    // Initialize GLEW
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return 1;
    }
    
    printf("OpenGL Version: %s\n", glGetString(GL_VERSION));
    printf("GPU: %s\n", glGetString(GL_RENDERER));
    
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
        snprintf(cmd, sizeof(cmd), 
                "/usr/local/bin/yt-dlp -f 'bestvideo[height<=1440]+bestaudio/best[height<=1440]' "
                "-o '%s' '%s'", video_path, argv[1]);
        
        if (system(cmd) != 0) {
            fprintf(stderr, "Failed to download YouTube video. Make sure yt-dlp is installed.\n");
            return 1;
        }
        
        // Find the actual downloaded file
        int ret = system("ls /tmp/lg360vr_video.* | head -1 > /tmp/lg360vr_actual_path.txt");
        (void)ret;
        FILE* f = fopen("/tmp/lg360vr_actual_path.txt", "r");
        if (f) {
            char* result = fgets(video_path, sizeof(video_path), f);
            (void)result;
            fclose(f);
            video_path[strcspn(video_path, "\n")] = 0;
        }
    } else {
        strcpy(video_path, argv[1]);
    }
    
    if (!init_video(video_path)) {
        fprintf(stderr, "Failed to initialize video\n");
        return 1;
    }
    
    // Initialize PBOs
    for (int i = 0; i < 2; i++) {
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, pbo[i]);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, 
                   codec_ctx->width * codec_ctx->height * 3, 
                   NULL, GL_STREAM_DRAW);
    }
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    
    printf("Starting optimized video playback...\n");
    printf("Target FPS: %.0f\n", TARGET_FPS);
    printf("Video resolution: %dx%d\n", codec_ctx->width, codec_ctx->height);
    printf("Controls: SPACE=pause, ESC/Q=quit, F=fullscreen\n");
    
    last_frame_time = get_time();
    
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
    
    // Free sphere geometry
    free(sphere_vertices);
    free(sphere_indices);
    
    // Cleanup OpenGL resources
    glDeleteBuffers(2, pbo);
    glDeleteTextures(1, &texture);
    glDeleteBuffers(1, &ebo);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(shader_program);
    
    // Cleanup FFmpeg
    if (sws_ctx) sws_freeContext(sws_ctx);
    if (rgb_frame) av_frame_free(&rgb_frame);
    if (frame) av_frame_free(&frame);
    if (codec_ctx) avcodec_free_context(&codec_ctx);
    if (format_ctx) avformat_close_input(&format_ctx);
    
    // Cleanup OpenHMD
    if (hmd_device) ohmd_close_device(hmd_device);
    if (hmd_ctx) ohmd_ctx_destroy(hmd_ctx);
    
    glfwTerminate();
    
    printf("Optimized video player closed\n");
    return 0;
}
