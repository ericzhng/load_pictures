#include <glad/glad.h>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

// Include png_loader headers
#include "loadpng.h"
#include "process_image.h" // For Image struct

#include <GLFW/glfw3.h>

#include <cmath>
#include <iostream>

// Global variables for image and texture
Image g_image = {nullptr, 0, 0};
GLuint g_textureID = 0;
GLuint g_shaderProgram = 0; // Global shader program ID

// Shader sources
const char *vertexShaderSource = R"(
    #version 330 core
    layout (location = 0) in vec3 aPos;
    layout (location = 1) in vec2 aTexCoord;

    out vec2 TexCoord;

    void main()
    {
        gl_Position = vec4(aPos.x, aPos.y, aPos.z, 1.0);
        TexCoord = aTexCoord;
    }
)";

const char *fragmentShaderSource = R"(
    #version 330 core
    out vec4 FragColor;

    in vec2 TexCoord;

    uniform sampler2D ourTexture;

    void main()
    {
        FragColor = texture(ourTexture, TexCoord);
    }
)";

// Utility function for compiling and linking shaders
GLuint createShaderProgram(const char *vertexSource,
                           const char *fragmentSource) {
  // Vertex shader
  GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(vertexShader, 1, &vertexSource, NULL);
  glCompileShader(vertexShader);
  // check for shader compile errors
  int success;
  char infoLog[512];
  glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
  if (!success) {
    glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
    std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n"
              << infoLog << std::endl;
  }

  // Fragment shader
  GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
  glCompileShader(fragmentShader);
  // check for shader compile errors
  glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
  if (!success) {
    glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
    std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n"
              << infoLog << std::endl;
  }

  // Link shaders
  GLuint shaderProgram = glCreateProgram();
  glAttachShader(shaderProgram, vertexShader);
  glAttachShader(shaderProgram, fragmentShader);
  glLinkProgram(shaderProgram);
  // check for linking errors
  glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
  if (!success) {
    glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
    std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n"
              << infoLog << std::endl;
  }

  glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
  if (!success) {
    glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
    std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n"
              << infoLog << std::endl;
  }

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  return shaderProgram;
}

// Function to load an image and create an OpenGL texture
void loadImage(const char *path) {
  // Clear previous image data
  if (g_image.img) {
    Delete_Image(&g_image);
    g_image = {nullptr, 0, 0};
  }
  if (g_textureID != 0) {
    glDeleteTextures(1, &g_textureID);
    g_textureID = 0;
  }

  // Load image data using png_loader
  unsigned char *img_data = nullptr;
  unsigned w, h;
  Load_Png_Swap(&img_data, &w, &h, path);

  if (img_data) {
    g_image.img = img_data;
    g_image.w = w;
    g_image.h = h;

    // Create OpenGL texture
    glGenTextures(1, &g_textureID);
    glBindTexture(GL_TEXTURE_2D, g_textureID);

    // Set the texture wrapping parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // Set texture filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Upload image data to texture
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, g_image.w, g_image.h, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, g_image.img);
    glGenerateMipmap(GL_TEXTURE_2D);
  } else {
    std::cerr << "Failed to load image: " << path << std::endl;
  }
}

// Function to apply an image effect (placeholder)
void applyEffect(const char *effectName) {
  if (g_image.img) {
    if (strcmp(effectName, "Grayscale") == 0) {
      // Create a temporary image for destination
      Image dest_image = {nullptr, 0, 0};
      Create_Image(&dest_image, g_image.w, g_image.h);
      // Grayscale effect (manual implementation since process_image.h doesn't
      // have a direct grayscale function)
      for (unsigned int i = 0; i < g_image.w * g_image.h; ++i) {
        unsigned char r = g_image.img[i * 4 + 0];
        unsigned char g = g_image.img[i * 4 + 1];
        unsigned char b = g_image.img[i * 4 + 2];
        unsigned char gray = (unsigned char)(0.299 * r + 0.587 * g + 0.114 * b);
        dest_image.img[i * 4 + 0] = gray;
        dest_image.img[i * 4 + 1] = gray;
        dest_image.img[i * 4 + 2] = gray;
        dest_image.img[i * 4 + 3] = g_image.img[i * 4 + 3]; // Alpha channel
      }
      // Replace original image data and update texture
      Delete_Image(&g_image);
      g_image = dest_image;
    } else if (strcmp(effectName, "Sepia") == 0) {
      // Create a temporary image for destination
      Image dest_image = {nullptr, 0, 0};
      Create_Image(&dest_image, g_image.w, g_image.h);
      // Sepia effect (manual implementation)
      for (unsigned int i = 0; i < g_image.w * g_image.h; ++i) {
        unsigned char r = g_image.img[i * 4 + 0];
        unsigned char g = g_image.img[i * 4 + 1];
        unsigned char b = g_image.img[i * 4 + 2];

        float tr = 0.393 * r + 0.769 * g + 0.189 * b;
        float tg = 0.349 * r + 0.686 * g + 0.168 * b;
        float tb = 0.272 * r + 0.534 * g + 0.131 * b;

        dest_image.img[i * 4 + 0] = (unsigned char)fmin(255, tr);
        dest_image.img[i * 4 + 1] = (unsigned char)fmin(255, tg);
        dest_image.img[i * 4 + 2] = (unsigned char)fmin(255, tb);
        dest_image.img[i * 4 + 3] = g_image.img[i * 4 + 3]; // Alpha channel
      }
      // Replace original image data and update texture
      Delete_Image(&g_image);
      g_image = dest_image;
    }
    // Update OpenGL texture
    if (g_textureID != 0) {
      glBindTexture(GL_TEXTURE_2D, g_textureID);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, g_image.w, g_image.h, GL_RGBA,
                      GL_UNSIGNED_BYTE, g_image.img);
      glGenerateMipmap(GL_TEXTURE_2D);
    }
  } else {
    std::cout << "No image loaded to apply effect." << std::endl;
  }
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
  glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);
}

int main(int argc, char **argv) {
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

  GLFWwindow *window = glfwCreateWindow(1280, 720, "Image Loader", NULL, NULL);
  if (window == NULL) {
    std::cout << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(window);
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cout << "Failed to initialize GLAD" << std::endl;
    return -1;
  }

  glViewport(0, 0, 1280, 720);

  // Create shader program
  g_shaderProgram =
      createShaderProgram(vertexShaderSource, fragmentShaderSource);

  // Setup quad VAO/VBO
  float vertices[] = {
      // positions        // texture coords
      -1.0f, 1.0f,  0.0f, 0.0f, 1.0f, // top-left
      -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, // bottom-left
      1.0f,  1.0f,  0.0f, 1.0f, 1.0f, // top-right
      1.0f,  -1.0f, 0.0f, 1.0f, 0.0f  // bottom-right
  };

  unsigned int VBO, VAO;
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);

  glBindVertexArray(VAO);

  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  // position attribute
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  // texture coord attribute
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);

  // Setup Dear ImGui context
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  (void)io;
  io.ConfigFlags |=
      ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
  io.ConfigFlags |=
      ImGuiConfigFlags_NavEnableGamepad; // Enable Gamepad Controls

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();

  // Setup Platform/Renderer backends
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init("#version 330");

  // Our state
  ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
  static char image_path[256] = "test.png"; // Placeholder for image path

  while (!glfwWindowShouldClose(window)) {
    processInput(window);

    // Start the Dear ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    {
      ImGui::Begin("Image Operations");

      ImGui::InputText("Image Path", image_path, IM_ARRAYSIZE(image_path));
      if (ImGui::Button("Load Image")) {
        loadImage(image_path);
      }
      if (ImGui::Button("Grayscale")) {
        applyEffect("Grayscale");
      }
      if (ImGui::Button("Sepia")) {
        applyEffect("Sepia");
      }

      // Display image if loaded
      if (g_textureID != 0) {
        ImGui::Image((void *)(intptr_t)g_textureID,
                     ImVec2((float)g_image.w, (float)g_image.h));
      }

      ImGui::End();
    }

    // Rendering
    ImGui::Render();
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w,
                 clear_color.z * clear_color.w, clear_color.w);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    // Render the image
    if (g_textureID != 0) {
      glUseProgram(g_shaderProgram);
      glBindTexture(GL_TEXTURE_2D, g_textureID);
      glBindVertexArray(VAO);
      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  // Cleanup
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  // Cleanup image data
  if (g_image.img) {
    Delete_Image(&g_image);
  }
  if (g_textureID != 0) {
    glDeleteTextures(1, &g_textureID);
  }
  if (g_shaderProgram != 0) {
    glDeleteProgram(g_shaderProgram);
  }
  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);
}
