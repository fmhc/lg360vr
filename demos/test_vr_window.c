/*
 * Test VR Window - Simple test to verify window creation on VR headset
 */

#include <stdio.h>
#include <stdlib.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <unistd.h>

int main() {
    printf("Testing VR window creation...\n");
    
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    // Get monitors
    int monitor_count;
    GLFWmonitor** monitors = glfwGetMonitors(&monitor_count);
    
    printf("Found %d monitors:\n", monitor_count);
    for (int i = 0; i < monitor_count; i++) {
        const char* name = glfwGetMonitorName(monitors[i]);
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        printf("  %d: %s (%dx%d)\n", i, name, mode->width, mode->height);
    }
    
    // Use the VR monitor (should be monitor 1 - DP-2)
    GLFWmonitor* vr_monitor = NULL;
    if (monitor_count > 1) {
        vr_monitor = monitors[1]; // Second monitor (VR headset)
        const char* name = glfwGetMonitorName(vr_monitor);
        const GLFWvidmode* mode = glfwGetVideoMode(vr_monitor);
        printf("Using VR monitor: %s (%dx%d)\n", name, mode->width, mode->height);
        
        // Create fullscreen window on VR monitor
        GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, 
                                            "VR Test - Red Screen", vr_monitor, NULL);
        
        if (!window) {
            fprintf(stderr, "Failed to create VR window\n");
            glfwTerminate();
            return 1;
        }
        
        glfwMakeContextCurrent(window);
        
        if (glewInit() != GLEW_OK) {
            fprintf(stderr, "Failed to initialize GLEW\n");
            return 1;
        }
        
        printf("VR window created successfully!\n");
        printf("You should see a RED screen on the VR headset for 10 seconds\n");
        
        // Clear to red color for 10 seconds
        for (int i = 0; i < 300; i++) { // 10 seconds at ~30fps
            glClearColor(1.0f, 0.0f, 0.0f, 1.0f); // Red
            glClear(GL_COLOR_BUFFER_BIT);
            glfwSwapBuffers(window);
            glfwPollEvents();
            usleep(33333); // ~30 FPS
            
            if (glfwWindowShouldClose(window)) break;
        }
        
        glfwDestroyWindow(window);
        printf("VR test completed\n");
    } else {
        printf("No VR monitor found - only laptop screen available\n");
    }
    
    glfwTerminate();
    return 0;
}
