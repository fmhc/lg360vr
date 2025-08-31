/*
 * LG 360 VR Fullscreen Demo
 * Creates a fullscreen window optimized for the LG 360 VR displays
 * Shows head tracking with visual feedback directly on the headset
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <signal.h>
#include <time.h>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <openhmd.h>

// LG 360 VR specifications
#define LG360VR_WIDTH  1440  // Total width (720 per eye)
#define LG360VR_HEIGHT 960   // Height
#define EYE_WIDTH      720   // Width per eye
#define EYE_HEIGHT     960   // Height per eye

// Global state
static volatile int running = 1;
static GLFWwindow* window = NULL;
static ohmd_context* hmd_ctx = NULL;
static ohmd_device* hmd_device = NULL;

// Demo state
static float rotation_angles[3] = {0.0f, 0.0f, 0.0f};
static int frame_count = 0;
static time_t start_time;

// OpenGL resources
static GLuint shader_program = 0;
static GLuint vao = 0;
static GLuint vbo = 0;

void signal_handler(int sig) {
    (void)sig;
    running = 0;
}

void error_callback(int error, const char* description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

// Simple vertex shader for 2D rendering
const char* vertex_shader_source = "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "layout (location = 1) in vec3 aColor;\n"
    "out vec3 vertexColor;\n"
    "uniform mat4 transform;\n"
    "void main() {\n"
    "    gl_Position = transform * vec4(aPos, 0.0, 1.0);\n"
    "    vertexColor = aColor;\n"
    "}\0";

// Fragment shader with dynamic colors
const char* fragment_shader_source = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec3 vertexColor;\n"
    "uniform float time;\n"
    "uniform vec3 headRotation;\n"
    "void main() {\n"
    "    vec3 color = vertexColor;\n"
    "    // Add rotation-based color effects\n"
    "    color.r += sin(headRotation.x) * 0.3;\n"
    "    color.g += sin(headRotation.y) * 0.3;\n"
    "    color.b += sin(headRotation.z) * 0.3;\n"
    "    // Add time-based pulsing\n"
    "    color *= (0.8 + 0.2 * sin(time * 2.0));\n"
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

void create_transform_matrix(float* matrix, float scale, float rotation, float tx, float ty) {
    float c = cosf(rotation);
    float s = sinf(rotation);
    
    // 4x4 transformation matrix
    matrix[0] = scale * c;  matrix[4] = -scale * s; matrix[8] = 0.0f; matrix[12] = tx;
    matrix[1] = scale * s;  matrix[5] = scale * c;  matrix[9] = 0.0f; matrix[13] = ty;
    matrix[2] = 0.0f;       matrix[6] = 0.0f;       matrix[10] = 1.0f; matrix[14] = 0.0f;
    matrix[3] = 0.0f;       matrix[7] = 0.0f;       matrix[11] = 0.0f; matrix[15] = 1.0f;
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
    
    // Create geometry for visual elements
    float vertices[] = {
        // Triangle (position + color)
        -0.5f, -0.5f,  1.0f, 0.0f, 0.0f,  // Bottom left - Red
         0.5f, -0.5f,  0.0f, 1.0f, 0.0f,  // Bottom right - Green
         0.0f,  0.5f,  0.0f, 0.0f, 1.0f   // Top - Blue
    };
    
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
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

void update_hmd_state() {
    ohmd_ctx_update(hmd_ctx);
    
    // Get rotation quaternion
    float rotation[4];
    if (ohmd_device_getf(hmd_device, OHMD_ROTATION_QUAT, rotation) == OHMD_S_OK) {
        // Convert quaternion to Euler angles
        float w = rotation[3], x = rotation[0], y = rotation[1], z = rotation[2];
        
        // Roll (x-axis rotation)
        float sinr_cosp = 2 * (w * x + y * z);
        float cosr_cosp = 1 - 2 * (x * x + y * y);
        rotation_angles[0] = atan2(sinr_cosp, cosr_cosp);
        
        // Pitch (y-axis rotation)
        float sinp = 2 * (w * y - z * x);
        if (fabs(sinp) >= 1)
            rotation_angles[1] = copysign(M_PI / 2, sinp);
        else
            rotation_angles[1] = asin(sinp);
        
        // Yaw (z-axis rotation)
        float siny_cosp = 2 * (w * z + x * y);
        float cosy_cosp = 1 - 2 * (y * y + z * z);
        rotation_angles[2] = atan2(siny_cosp, cosy_cosp);
    }
}

void render_eye(int eye) {
    // Set viewport for eye (left = 0, right = 1)
    glViewport(eye * EYE_WIDTH, 0, EYE_WIDTH, EYE_HEIGHT);
    
    // Create transformation matrix based on head rotation
    float transform[16];
    float scale = 0.5f + 0.3f * sinf(rotation_angles[0]); // Scale based on roll
    float rotation = rotation_angles[2] * 0.5f; // Rotate based on yaw
    float tx = sinf(rotation_angles[1]) * 0.3f; // Move based on pitch
    float ty = cosf(rotation_angles[0]) * 0.2f; // Move based on roll
    
    // Add eye offset
    tx += (eye == 0) ? -0.1f : 0.1f;
    
    create_transform_matrix(transform, scale, rotation, tx, ty);
    
    // Use shader program
    glUseProgram(shader_program);
    
    // Set uniforms
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "transform"), 1, GL_FALSE, transform);
    
    float current_time = (float)(time(NULL) - start_time);
    glUniform1f(glGetUniformLocation(shader_program, "time"), current_time);
    glUniform3fv(glGetUniformLocation(shader_program, "headRotation"), 1, rotation_angles);
    
    // Draw triangle
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

void render_frame() {
    // Clear with black background
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    // Update HMD state
    update_hmd_state();
    
    // Render both eyes
    render_eye(0); // Left eye
    render_eye(1); // Right eye
    
    glfwSwapBuffers(window);
}

void print_instructions() {
    printf("\n=== LG 360 VR Fullscreen Demo ===\n");
    printf("This creates a fullscreen window optimized for the LG 360 VR.\n\n");
    
    printf("SETUP INSTRUCTIONS:\n");
    printf("1. Connect your LG 360 VR via USB-C\n");
    printf("2. Put on the headset\n");
    printf("3. You should see colorful triangles that move with your head\n");
    printf("4. Move your head to see the triangles respond to rotation\n\n");
    
    printf("WHAT YOU SHOULD SEE:\n");
    printf("- Two triangles (one for each eye)\n");
    printf("- Colors change based on head rotation\n");
    printf("- Triangles move and scale with head movement\n");
    printf("- Pulsing brightness effect\n\n");
    
    printf("TROUBLESHOOTING:\n");
    printf("- If you see nothing in the headset, the display may not be active\n");
    printf("- Try running: sudo ./activate_lg360vr_display\n");
    printf("- Make sure the headset is properly connected\n");
    printf("- Check that the headset screens are on\n\n");
    
    printf("Press Ctrl+C to exit\n");
    printf("==========================================\n\n");
}

void print_status() {
    printf("\r[Frame %d] Roll: %6.1f° Pitch: %6.1f° Yaw: %6.1f° | Time: %lds", 
           frame_count++,
           rotation_angles[0] * 180.0f / M_PI,
           rotation_angles[1] * 180.0f / M_PI,
           rotation_angles[2] * 180.0f / M_PI,
           time(NULL) - start_time);
    fflush(stdout);
}

int main() {
    signal(SIGINT, signal_handler);
    start_time = time(NULL);
    
    print_instructions();
    
    // Initialize GLFW
    glfwSetErrorCallback(error_callback);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE); // Remove window decorations
    
    // Get primary monitor for fullscreen
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    
    printf("Creating fullscreen window (%dx%d)\n", LG360VR_WIDTH, LG360VR_HEIGHT);
    
    // Create fullscreen window with LG 360 VR dimensions
    window = glfwCreateWindow(LG360VR_WIDTH, LG360VR_HEIGHT, "LG 360 VR Demo", NULL, NULL);
    if (!window) {
        fprintf(stderr, "Failed to create GLFW window\n");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync
    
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
    
    printf("Demo started! Put on your LG 360 VR headset.\n");
    printf("You should see moving triangles that respond to head movement.\n\n");
    
    // Main render loop
    while (!glfwWindowShouldClose(window) && running) {
        glfwPollEvents();
        render_frame();
        print_status();
        usleep(16667); // ~60 FPS
    }
    
    printf("\n\nDemo completed!\n");
    
    // Cleanup
    if (hmd_device) ohmd_close_device(hmd_device);
    if (hmd_ctx) ohmd_ctx_destroy(hmd_ctx);
    
    glfwTerminate();
    
    return 0;
}
