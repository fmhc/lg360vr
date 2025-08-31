/*
 * Test VR Positioning - Force window to VR headset using positioning
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <unistd.h>

int main() {
    printf("Testing VR positioning (not fullscreen monitor selection)...\n");
    
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    int monitor_count;
    GLFWmonitor** monitors = glfwGetMonitors(&monitor_count);
    
    printf("Found %d monitors:\n", monitor_count);
    
    GLFWmonitor* vr_monitor = NULL;
    int vr_x = 0, vr_y = 0;
    int vr_width = 1440, vr_height = 960;
    
    for (int i = 0; i < monitor_count; i++) {
        const char* name = glfwGetMonitorName(monitors[i]);
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        int xpos, ypos;
        glfwGetMonitorPos(monitors[i], &xpos, &ypos);
        
        printf("  %d: %s (%dx%d) at (%d,%d)\n", i, name, mode->width, mode->height, xpos, ypos);
        
        if (mode->width == 1440 && mode->height == 960) {
            vr_monitor = monitors[i];
            vr_x = xpos;
            vr_y = ypos;
            vr_width = mode->width;
            vr_height = mode->height;
            printf("    -> VR headset found!\n");
        }
    }
    
    if (!vr_monitor) {
        printf("ERROR: No VR headset found!\n");
        glfwTerminate();
        return 1;
    }
    
    printf("\nVR Headset: %dx%d at position (%d,%d)\n", vr_width, vr_height, vr_x, vr_y);
    
    // Create windowed mode first
    GLFWwindow* window = glfwCreateWindow(vr_width, vr_height, 
                                        "VR Test - YELLOW", NULL, NULL);
    
    if (!window) {
        fprintf(stderr, "Failed to create window\n");
        glfwTerminate();
        return 1;
    }
    
    // Position the window on the VR display
    glfwSetWindowPos(window, vr_x, vr_y);
    
    // Now make it fullscreen on the VR monitor
    glfwSetWindowMonitor(window, vr_monitor, 0, 0, vr_width, vr_height, GLFW_DONT_CARE);
    
    glfwMakeContextCurrent(window);
    
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return 1;
    }
    
    printf("\nWindow positioned and made fullscreen on VR headset\n");
    printf("You should see a YELLOW screen on the VR headset for 5 seconds\n");
    printf("If it's still on laptop, there's a deeper issue\n");
    
    // Show yellow screen for 5 seconds
    for (int i = 0; i < 150; i++) {
        if (glfwWindowShouldClose(window)) break;
        
        glfwPollEvents();
        
        glClearColor(1.0f, 1.0f, 0.0f, 1.0f); // Yellow
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        
        usleep(33333);
    }
    
    glfwDestroyWindow(window);
    glfwTerminate();
    
    printf("VR positioning test completed\n");
    return 0;
}
