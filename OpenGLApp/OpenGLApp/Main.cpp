#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <cmath>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void handleSpaceAction();
glm::vec2 screenToWorld(double xpos, double ypos);

// Window settings in screen coordinates (pixels) [Example_00]
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Orthographic frustum half-extents in world space (glm::ortho) [06. OpenGL - Part III]
const float WORLD_HALF_W = 5.0f;
const float WORLD_HALF_H = 4.0f;

// Frame timing variables for frame-rate independent movement [Example17]
float deltaTime = 0.0f;
float lastFrame = 0.0f;
bool spacePressedLastFrame = false;

struct RoomBlock {
    glm::vec2 center;
    glm::vec2 size;
    glm::vec4 color;
};

struct Collectible {
    glm::vec2 pos;
    float baseScale;
    float phase;
    glm::vec4 color;
    bool collected;
    bool fedToCalcifer;
};

// Static room blocks (walls, counters, rectangles and squares from the top-down layout)
std::vector<RoomBlock> roomBlocks = {
    // Perimeter walls
    { glm::vec2(0.0f,  3.55f), glm::vec2(6.6f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(0.0f, -3.55f), glm::vec2(6.6f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(-3.18f,  0.0f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(3.18f,  0.0f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },

    // Upper & lateral/central layout rectangles and squares
    { glm::vec2(-0.40f,  3.05f), glm::vec2(3.60f, 0.65f), glm::vec4(0.46f, 0.44f, 0.42f, 1.0f) },
    { glm::vec2(-1.10f,  2.42f), glm::vec2(1.75f, 0.55f), glm::vec4(0.42f, 0.40f, 0.38f, 1.0f) },
    { glm::vec2(-1.55f,  0.95f), glm::vec2(0.85f, 1.45f), glm::vec4(0.44f, 0.42f, 0.40f, 1.0f) },
    { glm::vec2(-0.15f,  0.75f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) },       // central-left square
    { glm::vec2(1.05f, -0.10f), glm::vec2(1.05f, 2.65f), glm::vec4(0.47f, 0.45f, 0.43f, 1.0f) },        // central rectangle
    { glm::vec2(1.85f, -0.15f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) },        // right square
    { glm::vec2(-2.65f,  0.35f), glm::vec2(0.55f, 0.85f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(-2.70f, -0.95f), glm::vec2(0.55f, 1.15f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(-2.82f, -2.15f), glm::vec2(0.42f, 0.85f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(-2.65f, -3.05f), glm::vec2(0.65f, 0.38f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(-1.60f, -3.10f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) },       // bottom-left square
    { glm::vec2(2.25f, -2.25f), glm::vec2(1.15f, 0.85f), glm::vec4(0.44f, 0.42f, 0.40f, 1.0f) },
    { glm::vec2(2.55f, -3.10f), glm::vec2(0.55f, 0.65f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(1.75f, -3.20f), glm::vec2(0.75f, 0.48f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(0.85f, -3.25f), glm::vec2(0.75f, 0.35f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }
};

// Player position and size in world space
glm::vec2 playerPos(0.0f, -2.1f);
const float playerSpeed = 2.6f;
const float playerSize = 0.32f;

// Calcifer's hearth position (left circular/sphere placeholder) and base size
glm::vec2 hearthPos(-2.45f, 1.85f);
const float hearthSize = 0.95f;
const float calciferBaseSize = 0.42f;

// Minimal gameplay state: max 1 carried item at a time and count of items fed to Calcifer
int carriedItemIndex = -1;
int fedCount = 0;

// 6 collectibles placed in the central rectangle and lateral squares
std::vector<Collectible> items = {
    { glm::vec2(0.85f,  0.75f), 0.24f, 0.0f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false },
    { glm::vec2(1.05f, -0.10f), 0.24f, 1.1f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false },
    { glm::vec2(1.25f, -0.95f), 0.24f, 2.2f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false },
    { glm::vec2(-0.15f,  0.75f), 0.24f, 3.3f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false },
    { glm::vec2(1.85f, -0.15f), 0.24f, 4.4f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false },
    { glm::vec2(-1.60f, -3.10f), 0.24f, 5.5f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }
};

// Modern OpenGL 3.3 Core requires custom vertex and fragment shaders [04.2 OpenGL - Part I]
// Vertex shader transforms local vertices via projection * view * transform into clip space [06. OpenGL - Part III]
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"uniform mat4 transform;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"   gl_Position = projection * view * transform * vec4(aPos, 1.0);\n"
"}\0";

// Fragment shader outputs a uniform RGBA color for each rasterized fragment [Example_06]
const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec4 ourColor;\n"
"void main()\n"
"{\n"
"   FragColor = ourColor;\n"
"}\n\0";

int main()
{
    // 1. Initialize GLFW and configure OpenGL 3.3 Core Profile [Example_00, Example_03]
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // 2. Create window and set current OpenGL context [Example_00]
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Calcifer Room - Top-Down", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // 3. Load OpenGL function pointers at runtime via GLAD [04.1 Introduction to OpenGL, Example_00]
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // 4. Compile vertex and fragment shaders and link them into a shader program [Example_03]
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    // Shaders are linked into the program object and no longer needed individually [04.2 OpenGL - Part I]
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // 5. Define a unit quad (4 unique vertices, 6 indices for 2 triangles) in local space [Example_04]
    float vertices[] = {
         0.5f,  0.5f, 0.0f, // top right
         0.5f, -0.5f, 0.0f, // bottom right
        -0.5f, -0.5f, 0.0f, // bottom left
        -0.5f,  0.5f, 0.0f  // top left
    };
    unsigned int indices[] = {
        0, 1, 3, // first triangle
        1, 2, 3  // second triangle
    };

    // Configure VAO, VBO, and EBO so vertex attributes and index buffer binding are stored in the VAO [Example_04]
    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Attribute location 0: 3 floats per vertex (x, y, z), tightly packed (stride = 3 * sizeof(float)) [Example_04]
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // 6. Fixed orthographic projection matrix and identity view matrix (stationary top-down camera) [06. OpenGL - Part III]
    glm::mat4 projection = glm::ortho(-WORLD_HALF_W, WORLD_HALF_W, -WORLD_HALF_H, WORLD_HALF_H, -1.0f, 1.0f);
    glm::mat4 view = glm::mat4(1.0f);

    // Query uniform locations once outside the render loop [Example_06, Example_11]
    unsigned int transformLoc = glGetUniformLocation(shaderProgram, "transform");
    unsigned int viewLoc = glGetUniformLocation(shaderProgram, "view");
    unsigned int projLoc = glGetUniformLocation(shaderProgram, "projection");
    unsigned int colorLoc = glGetUniformLocation(shaderProgram, "ourColor");

    // 7. Render loop: runs each frame until window close is requested [Example_00, Example_17]
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        // Clear color buffer using double buffering (draw to back buffer, then swap) [04.2 OpenGL - Part I, Example_02]
        glClearColor(0.12f, 0.12f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Activate shader program, set view/projection matrices, and bind VAO [Example_04, Example_13]
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glBindVertexArray(VAO);

        // Draw room floor (always initialize glm::mat4 to identity matrix before transformations) [Example_11]
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::scale(model, glm::vec3(6.4f, 7.2f, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(0.24f, 0.23f, 0.22f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Draw room blocks from the layout (translate to block center, then scale to block size) [Example_11]
        for (const auto& block : roomBlocks)
        {
            model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(block.center.x, block.center.y, 0.0f));
            model = glm::scale(model, glm::vec3(block.size.x, block.size.y, 1.0f));
            glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform4fv(colorLoc, 1, glm::value_ptr(block.color));
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // Draw left hearth placeholder
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(hearthSize, hearthSize, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(0.38f, 0.35f, 0.33f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Draw animated Calcifer inside left hearth: pulsing scale over time + growth per fed item [Example_06, Example_11]
        float feedBoost = 1.0f + 0.08f * fedCount;
        float pulse = 1.0f + 0.14f * sin(currentFrame * 5.0f);
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(calciferBaseSize * pulse * feedBoost, calciferBaseSize * pulse * feedBoost, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(1.0f, 0.42f, 0.08f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Draw collectible items: floating vertical offset + continuous rotation around Z-axis [Example_12]
        // Note: in GLM multiplication order, translate comes before rotate in code so rotation happens around the item center
        for (size_t i = 0; i < items.size(); i++)
        {
            if (items[i].fedToCalcifer)
                continue;

            glm::vec2 drawPos = items[i].pos;
            float floatOffset = 0.08f * sin(currentFrame * 3.2f + items[i].phase);
            float scaleMult = 1.0f;

            if (static_cast<int>(i) == carriedItemIndex)
            {
                drawPos = playerPos + glm::vec2(0.0f, 0.35f);
                scaleMult = 0.8f;
            }

            model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(drawPos.x, drawPos.y + floatOffset, 0.0f));
            model = glm::rotate(model, currentFrame * 2.0f + items[i].phase, glm::vec3(0.0f, 0.0f, 1.0f));
            model = glm::scale(model, glm::vec3(items[i].baseScale * scaleMult, items[i].baseScale * scaleMult, 1.0f));
            glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform4fv(colorLoc, 1, glm::value_ptr(items[i].color));
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // Draw player
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(playerPos.x, playerPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(playerSize, playerSize, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(0.25f, 0.70f, 0.95f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Swap front/back buffers and poll window/input events [Example_00]
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // 8. Clean up GPU buffers, shader program, and GLFW resources before exiting [Example_04, Example_00]
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}

void handleSpaceAction()
{
    // Deposit carried item only when player is in front of or within Calcifer's hearth perimeter
    if (carriedItemIndex != -1)
    {
        float distCalcifer = glm::length(playerPos - hearthPos);
        float depositRadius = (playerSize + hearthSize) * 0.55f + 0.18f;
        if (distCalcifer <= depositRadius)
        {
            items[carriedItemIndex].fedToCalcifer = true;
            carriedItemIndex = -1;
            fedCount++;
            std::cout << "Calcifer fed! (" << fedCount << "/" << items.size() << ")" << std::endl;
            return;
        }
    }

    // Pick up at most one item when player is directly over it
    if (carriedItemIndex == -1)
    {
        for (size_t i = 0; i < items.size(); i++)
        {
            if (!items[i].collected && !items[i].fedToCalcifer)
            {
                float distItem = glm::length(playerPos - items[i].pos);
                float pickupRadius = (playerSize + items[i].baseScale) * 0.45f;
                if (distItem <= pickupRadius)
                {
                    items[i].collected = true;
                    carriedItemIndex = static_cast<int>(i);
                    std::cout << "Picked up item #" << i << std::endl;
                    break;
                }
            }
        }
    }
}


glm::vec2 screenToWorld(double xpos, double ypos)
{
    // Convert top-left screen pixel coordinates to Normalized Device Coordinates [-1, 1] [04.2 OpenGL - Part I]
    float ndcX = (static_cast<float>(xpos) / SCR_WIDTH) * 2.0f - 1.0f;
    float ndcY = 1.0f - (static_cast<float>(ypos) / SCR_HEIGHT) * 2.0f;
    return glm::vec2(ndcX * WORLD_HALF_W, ndcY * WORLD_HALF_H);
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Move player with WASD scaled by deltaTime [Example17]
    float velocity = playerSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        playerPos.y += velocity;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        playerPos.y -= velocity;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        playerPos.x -= velocity;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        playerPos.x += velocity;

    // Trigger pickup/deposit once per SPACE press
    bool spaceDown = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
    if (spaceDown && !spacePressedLastFrame)
    {
        handleSpaceAction();
    }
    spacePressedLastFrame = spaceDown;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // Update viewport when window is resized [Example_00, 04.2 OpenGL - Part I]
    glViewport(0, 0, width, height);
}