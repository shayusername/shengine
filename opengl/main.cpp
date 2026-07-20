#include <glad/glad.h>
#include  <GLFW/glfw3.h>
#include <iostream>

void framebufferSizeCallback(GLFWwindow*, int width, int height);
void processInput(GLFWwindow *window);

const unsigned int WIDTH = 800;
const unsigned int HEIGHT = 600;

int main() 
{
	// initialise GLFW 
	glfwInit();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	// create window object
	GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "shay", NULL, NULL);
	if (window == NULL)
	{
		std::cout << "failed to create window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);

	// initialise GLAD
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "failed to initialise GLAD" << std::endl;
		return -1;
	}

	// render loop
	while(!glfwWindowShouldClose(window))
	{
		processInput(window);

		// clear the screen to a colour
		glClearColor(0.5f, 0.5f, 0.1f, 1.f);
		glClear(GL_COLOR_BUFFER_BIT);

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	// clean up GLFW resources
	glfwTerminate();
	return 0; 
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
	// set viewport size
	glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window)
{
	// handle input by closing on escape click
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);
}