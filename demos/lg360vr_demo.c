/*
 * LG 360 VR Interactive Demo
 * Shows head tracking, button presses, and visual feedback
 * 
 * This demo creates a visual display that responds to:
 * - Head movement (rotation tracking)
 * - Button presses (OK and Back buttons)
 * - Real-time sensor data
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

// Configuration
#define WINDOW_WIDTH 1440
#define WINDOW_HEIGHT 960
#define EYE_WIDTH (WINDOW_WIDTH / 2)
#define EYE_HEIGHT WINDOW_HEIGHT

// Colors for different states
#define COLOR_NORMAL    {0.2f, 0.3f, 0.8f, 1.0f}  // Blue
#define COLOR_OK_PRESS  {0.2f, 0.8f, 0.2f, 1.0f}  // Green
#define COLOR_BACK_PRESS {0.8f, 0.2f, 0.2f, 1.0f} // Red
#define COLOR_BOTH_PRESS {0.8f, 0.8f, 0.2f, 1.0f} // Yellow

// Global state
static volatile int running = 1;
static GLFWwindow* window = NULL;
static ohmd_context* hmd_ctx = NULL;
static ohmd_device* hmd_device = NULL;

// Demo state
static float background_color[4] = COLOR_NORMAL;
static int ok_button_pressed = 0;
static int back_button_pressed = 0;
static float rotation_angles[3] = {0.0f, 0.0f, 0.0f}; // Roll, Pitch, Yaw
static int frame_count = 0;

// OpenGL resources
static GLuint shader_program = 0;
static GLuint vao = 0;
static GLuint vbo = 0;

// Cube vertices for 3D demo
static float cube_vertices[] = {
    // Front face
    -0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, 1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 0.0f,
    
    // Back face
    -0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.5f, 0.5f, 0.5f,
};

static unsigned int cube_indices[] = {
    // Front face
    0, 1, 2,  2, 3, 0,
    // Back face
    4, 5, 6,  6, 7, 4,
    // Left face
    7, 3, 0,  0, 4, 7,
    // Right face
    1, 5, 6,  6, 2, 1,
    // Top face
    3, 2, 6,  6, 7, 3,
    // Bottom face
    0, 1, 5,  5, 4, 0
};

void signal_handler(int sig) {
    (void)sig;
    running = 0;
}

void error_callback(int error, const char* description) {
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

// Vertex shader
const char* vertex_shader_source = "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec3 aColor;\n"
    "out vec3 vertexColor;\n"
    "uniform mat4 model;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "void main() {\n"
    "    gl_Position = projection * view * model * vec4(aPos, 1.0);\n"
    "    vertexColor = aColor;\n"
    "}\0";

// Fragment shader
const char* fragment_shader_source = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "in vec3 vertexColor;\n"
    "uniform vec4 backgroundColor;\n"
    "uniform float mixFactor;\n"
    "void main() {\n"
    "    FragColor = mix(vec4(vertexColor, 1.0), backgroundColor, mixFactor);\n"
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

void create_identity_matrix(float* matrix) {
    for (int i = 0; i < 16; i++) {
        matrix[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
}

void create_rotation_matrix(float* matrix, float roll, float pitch, float yaw) {
    float cr = cosf(roll), sr = sinf(roll);
    float cp = cosf(pitch), sp = sinf(pitch);
    float cy = cosf(yaw), sy = sinf(yaw);
    
    matrix[0] = cy * cp;
    matrix[1] = cy * sp * sr - sy * cr;
    matrix[2] = cy * sp * cr + sy * sr;
    matrix[3] = 0.0f;
    
    matrix[4] = sy * cp;
    matrix[5] = sy * sp * sr + cy * cr;
    matrix[6] = sy * sp * cr - cy * sr;
    matrix[7] = 0.0f;
    
    matrix[8] = -sp;
    matrix[9] = cp * sr;
    matrix[10] = cp * cr;
    matrix[11] = 0.0f;
    
    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 0.0f;
    matrix[15] = 1.0f;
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
    
    // Create VAO and VBO
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    
    GLuint ebo;
    glGenBuffers(1, &ebo);
    
    glBindVertexArray(vao);
    
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cube_vertices), cube_vertices, GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(cube_indices), cube_indices, GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glEnable(GL_DEPTH_TEST);
    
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
    
    // Check for button presses (this would need direct USB access)
    // For now, we'll simulate button presses based on head movement
    static int last_ok_state = 0, last_back_state = 0;
    
    // Simulate OK button press when looking up
    int current_ok = (rotation_angles[1] > 0.3f) ? 1 : 0;
    if (current_ok != last_ok_state) {
        ok_button_pressed = current_ok;
        if (current_ok) {
            printf("OK Button Pressed! (simulated by looking up)\n");
        }
        last_ok_state = current_ok;
    }
    
    // Simulate Back button press when looking down
    int current_back = (rotation_angles[1] < -0.3f) ? 1 : 0;
    if (current_back != last_back_state) {
        back_button_pressed = current_back;
        if (current_back) {
            printf("Back Button Pressed! (simulated by looking down)\n");
        }
        last_back_state = current_back;
    }
    
    // Update background color based on button states
    if (ok_button_pressed && back_button_pressed) {
        float color[] = COLOR_BOTH_PRESS;
        memcpy(background_color, color, sizeof(color));
    } else if (ok_button_pressed) {
        float color[] = COLOR_OK_PRESS;
        memcpy(background_color, color, sizeof(color));
    } else if (back_button_pressed) {
        float color[] = COLOR_BACK_PRESS;
        memcpy(background_color, color, sizeof(color));
    } else {
        float color[] = COLOR_NORMAL;
        memcpy(background_color, color, sizeof(color));
    }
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
    
    // Create model matrix with rotation
    float model_matrix[16];
    create_rotation_matrix(model_matrix, 
                          rotation_angles[0] * 0.5f, 
                          rotation_angles[1] * 0.5f, 
                          rotation_angles[2] * 0.5f);
    
    // Use shader program
    glUseProgram(shader_program);
    
    // Set uniforms
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "model"), 1, GL_FALSE, model_matrix);
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "view"), 1, GL_FALSE, view_matrix);
    glUniformMatrix4fv(glGetUniformLocation(shader_program, "projection"), 1, GL_FALSE, proj_matrix);
    glUniform4fv(glGetUniformLocation(shader_program, "backgroundColor"), 1, background_color);
    glUniform1f(glGetUniformLocation(shader_program, "mixFactor"), 0.3f);
    
    // Draw cube
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
}

void render_frame() {
    // Set background color
    glClearColor(background_color[0], background_color[1], background_color[2], background_color[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Update HMD state
    update_hmd_state();
    
    // Render both eyes
    render_eye(0); // Left eye
    render_eye(1); // Right eye
    
    glfwSwapBuffers(window);
}

void print_status() {
    printf("\r[Frame %d] Roll: %6.1f° Pitch: %6.1f° Yaw: %6.1f° | Buttons: %s%s", 
           frame_count++,
           rotation_angles[0] * 180.0f / M_PI,
           rotation_angles[1] * 180.0f / M_PI,
           rotation_angles[2] * 180.0f / M_PI,
           ok_button_pressed ? "OK " : "",
           back_button_pressed ? "BACK " : "");
    fflush(stdout);
}

int main() {
    printf("LG 360 VR Interactive Demo\n");
    printf("==========================\n");
    printf("This demo shows:\n");
    printf("- Real-time head tracking\n");
    printf("- Button press simulation\n");
    printf("- 3D visual feedback\n");
    printf("\nControls:\n");
    printf("- Move your head to rotate the cube\n");
    printf("- Look UP to simulate OK button (green)\n");
    printf("- Look DOWN to simulate Back button (red)\n");
    printf("- Press Ctrl+C to exit\n\n");
    
    signal(SIGINT, signal_handler);
    
    // Initialize GLFW
    glfwSetErrorCallback(error_callback);
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    // Create window
    window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "LG 360 VR Demo", NULL, NULL);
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
    
    printf("Demo started! Move your head and look up/down to test buttons.\n");
    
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
