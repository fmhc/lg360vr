/*
 * Test Monitor Selection - Debug which monitor is actually being used
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <unistd.h>

int main() {
    printf("Testing monitor selection logic...\n");
    
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        return 1;
    }
    
    int monitor_count;
    GLFWmonitor** monitors = glfwGetMonitors(&monitor_count);
    
    printf("Found %d monitors:\n", monitor_count);
    GLFWmonitor* selected_monitor = NULL;
    
    for (int i = 0; i < monitor_count; i++) {
        const char* name = glfwGetMonitorName(monitors[i]);
        const GLFWvidmode* mode = glfwGetVideoMode(monitors[i]);
        int xpos, ypos;
        glfwGetMonitorPos(monitors[i], &xpos, &ypos);
        
        printf("  %d: %s (%dx%d) at (%d,%d)\n", i, name, mode->width, mode->height, xpos, ypos);
        
        // Correct logic: Look for VR display characteristics
        if (mode->width == 1440 && mode->height == 960) {
            printf("    -> This is the VR headset (1440x960)\n");
            selected_monitor = monitors[i];
        } else if (strstr(name, "DP-") && !selected_monitor) {
            printf("    -> This is a DisplayPort device\n");
            selected_monitor = monitors[i];
        } else {
            printf("    -> This is likely the laptop screen\n");
        }
    }
    
    if (!selected_monitor) {
        printf("ERROR: No VR monitor found!\n");
        glfwTerminate();
        return 1;
    }
    
    const char* selected_name = glfwGetMonitorName(selected_monitor);
    const GLFWvidmode* selected_mode = glfwGetVideoMode(selected_monitor);
    int selected_x, selected_y;
    glfwGetMonitorPos(selected_monitor, &selected_x, &selected_y);
    
    printf("\nSelected VR Monitor: %s\n", selected_name);
    printf("Resolution: %dx%d\n", selected_mode->width, selected_mode->height);
    printf("Position: (%d,%d)\n", selected_x, selected_y);
    
    // Create a test window
    GLFWwindow* window = glfwCreateWindow(selected_mode->width, selected_mode->height, 
                                        "VR Monitor Test - GREEN", selected_monitor, NULL);
    
    if (!window) {
        fprintf(stderr, "Failed to create window\n");
        glfwTerminate();
        return 1;
    }
    
    glfwMakeContextCurrent(window);
    
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return 1;
    }
    
    printf("\nWindow created on selected monitor\n");
    printf("You should see a GREEN screen on the VR headset for 5 seconds\n");
    printf("If you see it on the laptop screen, the selection logic is wrong\n");
    
    // Show green screen for 5 seconds
    for (int i = 0; i < 150; i++) { // 5 seconds at 30fps
        if (glfwWindowShouldClose(window)) break;
        
        glfwPollEvents();
        
        glClearColor(0.0f, 1.0f, 0.0f, 1.0f); // Green
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        
        usleep(33333);
    }
    
    glfwDestroyWindow(window);
    glfwTerminate();
    
    printf("Monitor selection test completed\n");
    return 0;
}
