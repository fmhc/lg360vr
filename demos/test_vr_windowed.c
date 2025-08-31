/*
 * Test VR Windowed - Simple windowed mode on VR display
 */

#include <stdio.h>
#include <stdlib.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <unistd.h>

int main() {
    printf("Testing windowed mode on VR display...\n");
    
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    // VR headset is at position (1920, 0) with size 1440x960
    int vr_x = 1920;
    int vr_y = 0;
    int vr_width = 1440;
    int vr_height = 960;
    
    printf("Creating window at VR position: (%d,%d) size %dx%d\n", vr_x, vr_y, vr_width, vr_height);
    
    // Create windowed mode
    GLFWwindow* window = glfwCreateWindow(vr_width, vr_height, 
                                        "VR Test - MAGENTA Window", NULL, NULL);
    
    if (!window) {
        fprintf(stderr, "Failed to create window\n");
        glfwTerminate();
        return 1;
    }
    
    // Position the window on the VR display
    glfwSetWindowPos(window, vr_x, vr_y);
    
    glfwMakeContextCurrent(window);
    
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return 1;
    }
    
    printf("Window created and positioned\n");
    printf("You should see a MAGENTA window on the VR headset\n");
    printf("Press ESC to close or wait 10 seconds\n");
    
    // Show magenta screen
    for (int i = 0; i < 300; i++) { // 10 seconds
        if (glfwWindowShouldClose(window)) break;
        
        glfwPollEvents();
        
        // Check for ESC key
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            break;
        }
        
        glClearColor(1.0f, 0.0f, 1.0f, 1.0f); // Magenta
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        
        usleep(33333);
    }
    
    glfwDestroyWindow(window);
    glfwTerminate();
    
    printf("VR windowed test completed\n");
    return 0;
}
