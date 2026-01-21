#include <glad/glad.h>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

// Include png_loader headers
#include "loadpng.h"
#include "process_image.h" // For Image struct

#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <cmath>
#include <iostream>
#include <string>

// Windows-specific includes for file dialog
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#endif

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

// Forward declarations
void updateTexture();
void loadImage(const char *path);
void applyEffect(const char *effect);
void rotateLeft();
void rotateRight();
void rotate180();
void flipHorizontal();
void flipVertical();
void zoomImage(int scale);
void cropImage(int x, int y, int w, int h);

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

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  return shaderProgram;
}

// Function to open file dialog and return selected file path
std::string openFileDialog(GLFWwindow* window) {
#ifdef _WIN32
  OPENFILENAMEA ofn;
  char szFile[260] = {0};

  ZeroMemory(&ofn, sizeof(ofn));
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = glfwGetWin32Window(window);
  ofn.lpstrFile = szFile;
  ofn.nMaxFile = sizeof(szFile);
  ofn.lpstrFilter = "Image Files\0*.PNG;*.JPG;*.JPEG;*.BMP\0All Files\0*.*\0";
  ofn.nFilterIndex = 1;
  ofn.lpstrFileTitle = NULL;
  ofn.nMaxFileTitle = 0;
  ofn.lpstrInitialDir = NULL;
  ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;

  if (GetOpenFileNameA(&ofn) == TRUE) {
    return std::string(ofn.lpstrFile);
  }
#endif
  return "";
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
      updateTexture();
    }
  } else {
    std::cout << "No image loaded to apply effect." << std::endl;
  }
}

// Helper function to update texture after image transformation
void updateTexture() {
  if (g_textureID != 0) {
    glDeleteTextures(1, &g_textureID);
  }

  glGenTextures(1, &g_textureID);
  glBindTexture(GL_TEXTURE_2D, g_textureID);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, g_image.w, g_image.h, 0, GL_RGBA,
               GL_UNSIGNED_BYTE, g_image.img);
  glGenerateMipmap(GL_TEXTURE_2D);
}

// Transform operations
void rotateLeft() {
  if (g_image.img) {
    Image dest_image = {nullptr, 0, 0};
    Rotate_Left(&g_image, &dest_image);
    Delete_Image(&g_image);
    g_image = dest_image;
    updateTexture();
  }
}

void rotateRight() {
  if (g_image.img) {
    Image dest_image = {nullptr, 0, 0};
    Rotate_Right(&g_image, &dest_image);
    Delete_Image(&g_image);
    g_image = dest_image;
    updateTexture();
  }
}

void rotate180() {
  if (g_image.img) {
    Image dest_image = {nullptr, 0, 0};
    Rotate_180(&g_image, &dest_image);
    Delete_Image(&g_image);
    g_image = dest_image;
    updateTexture();
  }
}

void flipHorizontal() {
  if (g_image.img) {
    Image dest_image = {nullptr, 0, 0};
    Flip_Horizontal(&g_image, &dest_image);
    Delete_Image(&g_image);
    g_image = dest_image;
    updateTexture();
  }
}

void flipVertical() {
  if (g_image.img) {
    Image dest_image = {nullptr, 0, 0};
    Flip_Vertical(&g_image, &dest_image);
    Delete_Image(&g_image);
    g_image = dest_image;
    updateTexture();
  }
}

void zoomImage(int scale) {
  if (g_image.img && scale > 0 && scale <= 10) {
    // Zoom_Image modifies the Image struct in place
    // It frees the old buffer and creates a new one
    Zoom_Image(&g_image, scale);
    if (g_image.img) {
      updateTexture();
    } else {
      std::cout << "Error: Zoom operation failed" << std::endl;
    }
  }
}

void cropImage(int x, int y, int w, int h) {
  if (g_image.img && w > 0 && h > 0 &&
      x >= 0 && y >= 0 &&
      x + w <= (int)g_image.w && y + h <= (int)g_image.h) {
    Image dest_image = {nullptr, 0, 0};
    Crop_Image(&g_image, &dest_image, x, y, w, h);
    if (dest_image.img) {
      Delete_Image(&g_image);
      g_image = dest_image;
      updateTexture();
    } else {
      std::cout << "Error: Crop operation failed" << std::endl;
    }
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
    glfwTerminate();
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
  std::string current_image_path;

  // Crop state
  static int crop_x = 0, crop_y = 0, crop_w = 100, crop_h = 100;
  static int zoom_scale = 2;

  while (!glfwWindowShouldClose(window)) {
    processInput(window);

    // Start the Dear ImGui frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Render the image in the background first (before ImGui)
    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(clear_color.x * clear_color.w, clear_color.y * clear_color.w,
                 clear_color.z * clear_color.w, clear_color.w);
    glClear(GL_COLOR_BUFFER_BIT);

    // Render the image using OpenGL (underneath ImGui)
    if (g_textureID != 0) {
      glUseProgram(g_shaderProgram);
      glBindTexture(GL_TEXTURE_2D, g_textureID);
      glBindVertexArray(VAO);
      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    // Create UI window on top
    {
      ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
      ImGui::SetNextWindowSize(ImVec2(300, 0), ImGuiCond_FirstUseEver);
      ImGui::Begin("Image Operations", nullptr, ImGuiWindowFlags_AlwaysAutoResize);

      ImGui::Text("Image Loader");
      ImGui::Separator();

      if (ImGui::Button("Browse Image...", ImVec2(280, 0))) {
        std::string selected_path = openFileDialog(window);
        if (!selected_path.empty()) {
          current_image_path = selected_path;
          loadImage(current_image_path.c_str());
        }
      }

      if (!current_image_path.empty()) {
        ImGui::Text("File: %s", current_image_path.c_str());
      }

      if (g_textureID != 0) {
        ImGui::Text("Size: %dx%d", g_image.w, g_image.h);
      }

      ImGui::Separator();
      ImGui::Text("Effects:");

      if (ImGui::Button("Grayscale", ImVec2(135, 0))) {
        applyEffect("Grayscale");
      }
      ImGui::SameLine();
      if (ImGui::Button("Sepia", ImVec2(135, 0))) {
        applyEffect("Sepia");
      }

      ImGui::Separator();
      ImGui::Text("Rotate:");

      if (ImGui::Button("Left 90°", ImVec2(90, 0))) {
        rotateLeft();
      }
      ImGui::SameLine();
      if (ImGui::Button("Right 90°", ImVec2(90, 0))) {
        rotateRight();
      }
      ImGui::SameLine();
      if (ImGui::Button("180°", ImVec2(90, 0))) {
        rotate180();
      }

      ImGui::Separator();
      ImGui::Text("Flip:");

      if (ImGui::Button("Horizontal", ImVec2(135, 0))) {
        flipHorizontal();
      }
      ImGui::SameLine();
      if (ImGui::Button("Vertical", ImVec2(135, 0))) {
        flipVertical();
      }

      ImGui::Separator();
      ImGui::Text("Zoom:");

      ImGui::SliderInt("Scale", &zoom_scale, 1, 10);
      if (ImGui::Button("Apply Zoom", ImVec2(280, 0))) {
        zoomImage(zoom_scale);
      }

      ImGui::Separator();
      ImGui::Text("Crop:");

      if (g_textureID != 0) {
        ImGui::Text("Image: %dx%d", g_image.w, g_image.h);
        ImGui::SliderInt("X", &crop_x, 0, (int)g_image.w - 1);
        ImGui::SliderInt("Y", &crop_y, 0, (int)g_image.h - 1);
        ImGui::SliderInt("Width", &crop_w, 1, (int)g_image.w - crop_x);
        ImGui::SliderInt("Height", &crop_h, 1, (int)g_image.h - crop_y);

        if (ImGui::Button("Apply Crop", ImVec2(280, 0))) {
          cropImage(crop_x, crop_y, crop_w, crop_h);
          // Reset crop values after cropping to match new image dimensions
          crop_x = 0;
          crop_y = 0;
          crop_w = (int)g_image.w > 100 ? 100 : (int)g_image.w;
          crop_h = (int)g_image.h > 100 ? 100 : (int)g_image.h;
        }
      }

      ImGui::End();
    }

    // Rendering ImGui on top
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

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
