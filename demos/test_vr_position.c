/*
 * Test VR Position - Force window to VR headset using window positioning
 */

#include <stdio.h>
#include <stdlib.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <unistd.h>

int main() {
    printf("Testing VR window positioning...\n");
    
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
        int xpos, ypos;
        glfwGetMonitorPos(monitors[i], &xpos, &ypos);
        printf("  %d: %s (%dx%d) at position (%d,%d)\n", i, name, mode->width, mode->height, xpos, ypos);
    }
    
    if (monitor_count < 2) {
        printf("Need at least 2 monitors for VR test\n");
        glfwTerminate();
        return 1;
    }
    
    // Get VR monitor info (should be DP-2)
    GLFWmonitor* vr_monitor = monitors[1];
    const GLFWvidmode* vr_mode = glfwGetVideoMode(vr_monitor);
    int vr_x, vr_y;
    glfwGetMonitorPos(vr_monitor, &vr_x, &vr_y);
    
    printf("VR Monitor: %s at (%d,%d) size %dx%d\n", 
           glfwGetMonitorName(vr_monitor), vr_x, vr_y, vr_mode->width, vr_mode->height);
    
    // Create windowed mode first, then position it
    GLFWwindow* window = glfwCreateWindow(vr_mode->width, vr_mode->height, 
                                        "VR Test - Blue Screen", NULL, NULL);
    
    if (!window) {
        fprintf(stderr, "Failed to create window\n");
        glfwTerminate();
        return 1;
    }
    
    // Position window on VR monitor
    glfwSetWindowPos(window, vr_x, vr_y);
    
    // Make it fullscreen on the VR monitor
    glfwSetWindowMonitor(window, vr_monitor, 0, 0, vr_mode->width, vr_mode->height, vr_mode->refreshRate);
    
    glfwMakeContextCurrent(window);
    
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return 1;
    }
    
    printf("Window positioned on VR monitor\n");
    printf("You should see a BLUE screen on the VR headset for 10 seconds\n");
    printf("Press ESC to exit early\n");
    
    // Clear to blue color for 10 seconds
    for (int i = 0; i < 300; i++) { // 10 seconds at ~30fps
        if (glfwWindowShouldClose(window)) break;
        
        glfwPollEvents();
        
        // Check for ESC key
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            break;
        }
        
        glClearColor(0.0f, 0.0f, 1.0f, 1.0f); // Blue
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        
        usleep(33333); // ~30 FPS
    }
    
    glfwDestroyWindow(window);
    glfwTerminate();
    
    printf("VR position test completed\n");
    return 0;
}
