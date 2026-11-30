#include <glad/glad.h> // GLAD deve essere incluso prima di GLFW [Slide 04.2 - pagina 5]
#include <GLFW/glfw3.h>

// [Slide 06 - pagina 5]
#include <glm/glm.hpp> 
#include <glm/gtc/matrix_transform.hpp> 
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <cmath> // [Example_06]

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void handleSpaceAction();
glm::vec2 screenToWorld(double xpos, double ypos);

// Dimensioni finestra in coordinate schermo
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Semi-ampiezze del frustum ortografico in world space per la camera zenitale fissa [Slide 06 - pagina 24]
const float WORLD_HALF_W = 5.0f;
const float WORLD_HALF_H = 4.0f;

// Variabili deltaTime e lastFrame per rendere la velocità indipendente dal frame rate [Example_17]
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

// Creazione mondo di gioco - Muri perimetrali, mobili e ostacoli (per adesso non implementati)
std::vector<RoomBlock> roomBlocks = {
    // Muri perimetrali
    { glm::vec2(0.0f,  3.55f), glm::vec2(6.6f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(0.0f, -3.55f), glm::vec2(6.6f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(-3.18f,  0.0f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(3.18f,  0.0f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },

    // Rettangoli e quadrati per identificare tavoli, sedie e mobili vari
    { glm::vec2(-0.40f,  3.05f), glm::vec2(3.60f, 0.65f), glm::vec4(0.46f, 0.44f, 0.42f, 1.0f) },
    { glm::vec2(-1.10f,  2.42f), glm::vec2(1.75f, 0.55f), glm::vec4(0.42f, 0.40f, 0.38f, 1.0f) },
    { glm::vec2(-1.55f,  0.95f), glm::vec2(0.85f, 1.45f), glm::vec4(0.44f, 0.42f, 0.40f, 1.0f) },
    { glm::vec2(-0.15f,  0.75f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) }, // sedia_1 vicino al tavolo centrale
    { glm::vec2(1.05f, -0.10f), glm::vec2(1.05f, 2.65f), glm::vec4(0.47f, 0.45f, 0.43f, 1.0f) }, // tavolo grande
    { glm::vec2(1.85f, -0.15f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) }, // sedia_2 vicino al tavolo centrale
    { glm::vec2(-2.65f,  0.35f), glm::vec2(0.55f, 0.85f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }, // armadietto sinistra
    { glm::vec2(-2.70f, -0.95f), glm::vec2(0.55f, 1.15f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }, // scaffale sinistra
    { glm::vec2(-2.82f, -2.15f), glm::vec2(0.42f, 0.85f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }, // mobile sinistra
    { glm::vec2(-2.65f, -3.05f), glm::vec2(0.65f, 0.38f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(-1.60f, -3.10f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) },
    { glm::vec2(2.25f, -2.25f), glm::vec2(1.15f, 0.85f), glm::vec4(0.44f, 0.42f, 0.40f, 1.0f) },
    { glm::vec2(2.55f, -3.10f), glm::vec2(0.55f, 0.65f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(1.75f, -3.20f), glm::vec2(0.75f, 0.48f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(0.85f, -3.25f), glm::vec2(0.75f, 0.35f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }
};

// Posizione e dimensione del giocatore
glm::vec2 playerPos(0.0f, -2.1f);
const float playerSpeed = 2.6f;
const float playerSize = 0.32f;

// Posizione e dimensione del caminetto/sfera in alto a sinistra e di Calcifer
glm::vec2 hearthPos(-2.35f, 1.85f);
const float hearthSize = 0.95f;
const float calciferBaseSize = 0.42f;

// Minimal logic: un solo oggetto trasportato alla volta dal giocatore e conteggio oggetti depositati a Calcifer
int carriedItemIndex = -1;
int fedCount = 0;

// 6 oggetti raccoglibili distribuiti (posizione fissa) [Volendo si possono randomizzare]
std::vector<Collectible> items = {
    { glm::vec2(1.05f,  0.55f), 0.24f, 0.0f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false }, // 1° nel grande rettangolo centrale
    { glm::vec2(1.05f, -0.75f), 0.24f, 1.1f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false }, // 2° nel grande rettangolo centrale
    { glm::vec2(2.80f,  3.15f), 0.24f, 2.2f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // angolo a destra della stanza
    { glm::vec2(-2.80f, -3.15f), 0.24f, 3.3f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // angolo a sinistra della stanza
    { glm::vec2(-2.82f, -2.15f), 0.24f, 4.4f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // 3° rettangolo sul lato sinistro
    { glm::vec2(1.85f,  0.45f), 0.24f, 5.5f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }  // cerchio vicino al rettangolo centrale
};

// Definizione vertex shader e fragment shader interni al main.cpp (Non riesce a riconoscere la chiamata a file esterni)
// Vertex shader in GLSL: riceve l'attributo posizione (location = 0) e porta il vertice in clip space [Slide 04.2 - pagina 50, Slide 06 - pagina 29]
const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"uniform mat4 transform;\n"
"uniform mat4 view;\n"
"uniform mat4 projection;\n"
"void main()\n"
"{\n"
"   gl_Position = projection * view * transform * vec4(aPos, 1.0);\n"
"}\0";

// Fragment shader in GLSL: scrive il colore finale RGBA del fragment tramite una uniform globale [Slide 04.2 - pagina 56, Slide 05 - pagina 20]
const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec4 ourColor;\n"
"void main()\n"
"{\n"
"   FragColor = ourColor;\n"
"}\n\0";

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation e associazione dell'OpenGL context alla finestra [Example_00, Slide 04.2 - pagina 10]
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Calcifer Room", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    // Registra la callback per aggiornare il viewport quando cambia la dimensione della finestra [Example_00, Slide 04.2 - pagina 17-18]
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // glad: carica i puntatori a funzione OpenGL a runtime prima di chiamare funzioni gl* [Example_00, Slide 04.2 - pagina 14]
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // [Example_03, Slide 04.2 - pagina 54-55]
    // vertex shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    // check for shader compile errors
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    // fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    // check for shader compile errors
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    // link shaders in un unico shader program object [Example_03, Slide 04.2 - pagina 59-61]
    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    // check for linking errors
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    // Elimina i singoli shader object dopo il linking perché non più necessari [Example_03, Slide 04.2 - pagina 62]
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // set up vertex data (and buffer(s)) and configure vertex attributes: quad unitario con EBO per evitare vertici duplicati [Example_04, Slide 04.2 - pagina 79-82]
    float vertices[] = {
         0.5f,  0.5f, 0.0f, // top right
         0.5f, -0.5f, 0.0f, // bottom right
        -0.5f, -0.5f, 0.0f, // bottom left
        -0.5f,  0.5f, 0.0f  // top left
    };
    unsigned int indices[] = { // note that we start from 0! [Example_04]
        0, 1, 3, // first Triangle
        1, 2, 3  // second Triangle
    };
    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO); // Crea un Vertex Array Object per salvare configurazione attributi ed EBO [Example_04, Slide 04.2 - pagina 71-73]
    glGenBuffers(1, &VBO); // Crea un Vertex Buffer Object per memorizzare i dati dei vertici nella memoria GPU [Example_04, Slide 04.2 - pagina 44-45]
    glGenBuffers(1, &EBO); // Crea un Element Buffer Object per memorizzare gli indici di disegno [Example_04, Slide 04.2 - pagina 81]

    // bind the Vertex Array Object first, then bind and set vertex buffer(s), and then configure vertex attributes(s) [Example_04]
    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW); // Copia i vertici sul target GL_ARRAY_BUFFER per uso statico [Example_04, Slide 04.2 - pagina 46-48]

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW); // Copia gli indici nel target GL_ELEMENT_ARRAY_BUFFER salvato nel VAO [Example_04, Slide 04.2 - pagina 83, 86]

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Proiezione ortografica con frustum box per la vista dall'alto e view identità (camera zenitale fissa) [Slide 06 - pagina 24]
    glm::mat4 projection = glm::ortho(-WORLD_HALF_W, WORLD_HALF_W, -WORLD_HALF_H, WORLD_HALF_H, -1.0f, 1.0f);
    glm::mat4 view = glm::mat4(1.0f);

    // Recupera le location delle uniform prima del loop per evitarne la ricerca a ogni frame [Example_06, Example_11, Slide 05 - pagina 21]
    unsigned int transformLoc = glGetUniformLocation(shaderProgram, "transform");
    unsigned int viewLoc = glGetUniformLocation(shaderProgram, "view");
    unsigned int projLoc = glGetUniformLocation(shaderProgram, "projection");
    unsigned int colorLoc = glGetUniformLocation(shaderProgram, "ourColor");

    // render loop: disegna continuamente i frame finché non viene richiesta la chiusura della finestra [Example_00, Example_02, Slide 04.2 - pagina 19]
    while (!glfwWindowShouldClose(window))
    {
        // Aggiorna deltaTime tra frame corrente e precedente per movimenti uniformi su qualsiasi hardware [Example_17, Slide 06 - pagina 57-58]
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input [Example_02]
        processInput(window);

        // render: pulisce il color buffer con il colore impostato per evitare residui del frame precedente [Example_02, Slide 04.2 - pagina 30-31]
        glClearColor(0.12f, 0.12f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Attiva lo shader program, invia view e projection e associa il VAO prima delle draw call [Example_04, Example_13, Slide 04.2 - pagina 76]
        glUseProgram(shaderProgram);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glBindVertexArray(VAO);

        // Pavimento della stanza: parte sempre dalla matrice identità prima di applicare la scala [Example_11, Slide 06 - pagina 7]
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::scale(model, glm::vec3(6.4f, 7.2f, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(0.24f, 0.23f, 0.22f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0); // Disegna i 6 indici (2 triangoli) salvati nell'EBO del VAO [Example_04, Slide 04.2 - pagina 84]

        // Blocchi statici della piantina: trasla al centro del blocco e scala alle sue dimensioni [Example_11, Slide 06 - pagina 10-11]
        for (const auto& block : roomBlocks)
        {
            model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(block.center.x, block.center.y, 0.0f));
            model = glm::scale(model, glm::vec3(block.size.x, block.size.y, 1.0f));
            glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
            glUniform4fv(colorLoc, 1, glm::value_ptr(block.color));
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // Placeholder del caminetto/sfera in alto a sinistra
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(hearthSize, hearthSize, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(0.38f, 0.35f, 0.33f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Calcifer animato: usa glfwGetTime() e sin() per far pulsare la scala nel tempo [Example_06, Example_11, Slide 05 - pagina 22]
        float feedBoost = 1.0f + 0.08f * fedCount;
        float pulse = 1.0f + 0.14f * sin(currentFrame * 5.0f);
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(calciferBaseSize * pulse * feedBoost, calciferBaseSize * pulse * feedBoost, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(1.0f, 0.42f, 0.08f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Oggetti raccoglibili: applica traslazione (con fluttuazione), rotazione su Z nel tempo e scala [Example_11, Example_12, Slide 06 - pagina 14]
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

        // Giocatore nello spazio
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(playerPos.x, playerPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(playerSize, playerSize, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniform4fv(colorLoc, 1, glm::value_ptr(glm::vec4(0.25f, 0.70f, 0.95f, 1.0f)));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // glfw: swap buffers per evitare flickering (double buffer) e poll events per elaborare gli eventi di input [Example_00, Slide 04.2 - pagina 21-22]
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // optional: de-allocate all resources once they've outlived their purpose [Example_04, Slide 04.2 - pagina 23]
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    // glfw: terminate, clearing all previously allocated GLFW resources [Example_00, Slide 04.2 - pagina 23]
    glfwTerminate();
    return 0;
}

void handleSpaceAction()
{
    // Deposita l'oggetto trasportato quando il giocatore è davanti o nel perimetro di Calcifer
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

    // Raccoglie un solo oggetto alla volta quando il giocatore si trova sopra di esso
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
    // Converte coordinate schermo (y dall'alto) in NDC [-1, 1] (y verso l'alto) e poi in coordinate mondo [Slide 04.2 - pagina 44, Slide 06 - pagina 24]
    float ndcX = (static_cast<float>(xpos) / SCR_WIDTH) * 2.0f - 1.0f;
    float ndcY = 1.0f - (static_cast<float>(ypos) / SCR_HEIGHT) * 2.0f;
    return glm::vec2(ndcX * WORLD_HALF_W, ndcY * WORLD_HALF_H);
}


// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly [Example_01]
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Comandi di movimento del giocatore WASD [Example_01, Example_17, Slide 06 - pagina 58]
    float velocity = playerSpeed * deltaTime;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        playerPos.y += velocity;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        playerPos.y -= velocity;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        playerPos.x -= velocity;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        playerPos.x += velocity;

    // Si usa SPACE per raccogliere e depositare un oggetto (basta cliccarlo una sola volta)
    bool spaceDown = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
    if (spaceDown && !spacePressedLastFrame)
    {
        handleSpaceAction();
    }
    spacePressedLastFrame = spaceDown;
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes [Example_00, Slide 04.2 - pagina 18]
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // Aggiorna il viewport per adattare la trasformazione da NDC a coordinate schermo [Slide 04.2 - pagina 16, 44]
    glViewport(0, 0, width, height);
}