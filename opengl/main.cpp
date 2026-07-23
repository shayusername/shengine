#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>

void framebufferSizeCallback(GLFWwindow*, int width, int height);
void processInput(GLFWwindow *window);

const unsigned int WIDTH = 800;
const unsigned int HEIGHT = 800;

// vertex shader
const char* vertexShader = "#version 330 core\n"
	"layout (location = 0) in vec3 aPos;\n"
	"layout (location = 1) in vec3 aCol;\n"
	"out vec3 col;\n"
	"void main()\n"
	"{\n"
	"	gl_Position = vec4(aPos, 1.f);\n"
	"   col = aCol;\n"
	"}\0";

// fragment shader
const char* fragmentShader = "#version 330 core\n"
	"out vec4 fragCol;\n"
	"in vec3 col;\n"
	"void main()\n"
	"{\n"
	"	fragCol = vec4(col, 1.f);\n"
	"}\0";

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

	// used for checking errors
	int success;
	char infoLog[512];

	// define vertices
	float vertices[] = {
		 0.5f, -0.5f, 0.f,  1.f, 0.f, 0.f,
		-0.5f, -0.5f, 0.f,  0.f, 1.f, 0.f,
		 0.f,   0.5f, 0.f,  0.f, 0.f, 1.f,
	};

	// define indices
	unsigned int indices[] = {
		0, 1, 2
	};

	// create the element buffer object
	unsigned int EBO;
	glGenBuffers(1, &EBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	// create vertex buffer objects to store a large number of vertices
	unsigned int VBO;
	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	// create vertex shader
	unsigned int VS;
	VS = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(VS, 1, &vertexShader, NULL);
	glCompileShader(VS);

	// check for errors
	glGetShaderiv(VS, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(VS, 512, NULL, infoLog);
		std::cout << "failed to compile shader vertex\n" << infoLog << std::endl;
	}

	// create fragment shader
	unsigned int FS;
	FS = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(FS, 1, &fragmentShader, NULL);
	glCompileShader(FS);

	// create shader program
	unsigned int shaderProgram;
	shaderProgram = glCreateProgram();
	glAttachShader(shaderProgram, VS);
	glAttachShader(shaderProgram, FS);
	glLinkProgram(shaderProgram);

	// check for errors
	glGetShaderiv(shaderProgram, GL_LINK_STATUS, &success);
	if (!success)
	{
		glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
		std::cout << "failed to create shader program\n" << infoLog << std::endl;
	}

	// active shader program and delete shader objects
	glUseProgram(shaderProgram);
	glDeleteShader(VS);
	glDeleteShader(FS);

	// tell opengl how to interpret the vertex data
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	// create vertex array object
	unsigned int VAO;
	glGenVertexArrays(1, &VAO);

	// initialise vertex array object
	glBindVertexArray(VAO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
	// this is where we tell opengl the layout of the vertices
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0); // position
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float))); // colour
	glEnableVertexAttribArray(1);

	// enable wireframe mode
	//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	// render loop
	while(!glfwWindowShouldClose(window))
	{
		processInput(window);

		// clear the screen to a colour
		glClearColor(0.1f, 0.1f, 0.1f, 1.f);
		glClear(GL_COLOR_BUFFER_BIT);
		
		// change colour
		float time = glfwGetTime();
		float r = (sin(time) / 2.f) + 0.5f;
		float g = (cos(time) / 2.f) + 0.5f;
		float b = (-sin(time) / 2.f) + 0.5f;
		int vertexCol = glGetUniformLocation(shaderProgram, "col");

		// draw the object from the vertex array object
		glUseProgram(shaderProgram);
		glUniform4f(vertexCol, r, g, b, 1.f);
		glBindVertexArray(VAO);
		glDrawElements(GL_TRIANGLES, sizeof(indices), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);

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