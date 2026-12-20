#include <glad/glad.h> // GLAD deve essere incluso prima di GLFW [Slide 04.2 - pagina 5]
#include <GLFW/glfw3.h>
#include "stb_image.h"

// [Slide 06 - pagina 5]
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Classe Shader: legge shader.vs/.fs, compila, linka e fornisce use() e i setter delle uniform [Example_08, Slide 05 - A shader class]
#include "shader_s.h"
// Classe Model (Assimp) per caricare modelli 3D esportati da Blender [Slide 9.2 - pagina 21]
#include "model.h"

#include <iostream>
#include <vector>
#include <cmath> // [Example_06]
#include <map>
#include <string>

// FreeType per il rendering del testo [Slide 9.3 - Text rendering, FreeType]
#include <ft2build.h>
#include FT_FREETYPE_H

// irrKlang per musica di sottofondo ed effetti sonori [Slide 9.3 - Sounds, pagina 21]
#include <irrKlang.h>

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);

// Funzioni di interazione per prossimita' (World Space)
void handleSpaceAction();
bool tryPickupProximity();
bool tryFeedProximity();
void updateNearbyItem();

// Rendering del testo con FreeType [Slide 9.3 - Text rendering]
bool initText(const std::string& fontPath);
void RenderText(Shader& s, const std::string& text, float x, float y, float scale, glm::vec3 color);
float TextWidth(const std::string& text, float scale);

// Dimensioni finestra in coordinate schermo [Example_00]
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Semi-ampiezze del frustum ortografico in world space per la camera zenitale fissa [Slide 06 - pagina 25]
const float WORLD_HALF_W = 5.0f;
const float WORLD_HALF_H = 4.0f;

// Variabili deltaTime e lastFrame per rendere la velocita' indipendente dal frame rate [Example_17, Slide 06 - pagine 56-57]
float deltaTime = 0.0f;
float lastFrame = 0.0f;
bool spacePressedLastFrame = false;

// Indice dell'oggetto piu' vicino al giocatore, entro il raggio di interazione (-1 = nessuno)
int hoveredItemIndex = -1;

// Timer di partita: allo scadere la partita si interrompe e compare "GAME OVER"
const float GAME_DURATION = 60.0f; // durata della partita in secondi
float gameStartTime = 0.0f;
float timeLeft = GAME_DURATION;
bool gameOver = false;
bool gameWon = false; // vero quando tutti gli oggetti sono stati dati a Calcifer: il timer si ferma

// Motore audio globale irrKlang e percorsi dei file audio [Slide 9.3 - Sounds, pagine 21-22]
irrklang::ISoundEngine* soundEngine = nullptr;
const char* AUDIO_BGM = "resources/audio/Merry_Go_Round_of_Life.mp3";      // Musica di sottofondo (loop)
const char* AUDIO_PICKUP = "resources/audio/drop_select_006.ogg";   // Raccolta oggetto
const char* AUDIO_DEPOSIT = "resources/audio/flames.mp3";  // Deposito oggetto a Calcifer
const char* AUDIO_VICTORY = "resources/audio/Victory.mp3";  // Effetto vittoria
const char* AUDIO_GAMEOVER = "resources/audio/GameOver.mp3"; // Effetto sconfitta

// Dati di ogni glifo caricato con FreeType [Slide 9.3 - Text rendering, pagina 11]
struct Character {
    unsigned int TextureID; // ID handle della texture del glifo
    glm::ivec2 Size;        // Dimensione del glifo
    glm::ivec2 Bearing;     // Offset dalla baseline all'angolo in alto a sinistra del glifo
    unsigned int Advance;   // Distanza orizzontale (in 1/64 pixel) per passare al glifo successivo
};
std::map<char, Character> Characters;
unsigned int textVAO = 0, textVBO = 0;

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

// Fluttuazione verticale dell'oggetto tramite funzione sinusoidale nel tempo [Slide 05 - pagina 21]
inline float itemFloatOffset(const Collectible& item, float time)
{
    return 0.08f * sin(time * 3.2f + item.phase);
}

// Creazione mondo di gioco: muri perimetrali, mobili e ostacoli
std::vector<RoomBlock> roomBlocks = {
    // Muri perimetrali
    { glm::vec2(0.00f,  3.55f), glm::vec2(6.60f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(0.00f, -3.55f), glm::vec2(6.60f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(-3.18f,  0.00f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(3.18f,  0.00f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },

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
const float calciferBaseSize = 0.7f;

// Minimal logic: un solo oggetto trasportato alla volta dal giocatore e conteggio oggetti depositati a Calcifer
int carriedItemIndex = -1;
int fedCount = 0;

// Configurazione del modello 3D importato con Assimp (sostituisce il quadratino all'indice 0)
const int MODEL_ITEM_INDEX = 0;
const float CUSTOM_MODEL_SCALE = 0.15f; // Regola questa scala se il tuo .obj appare troppo grande o piccolo

// 6 oggetti raccoglibili distribuiti
std::vector<Collectible> items = {
    { glm::vec2(1.05f,  0.55f), 0.24f, 0.0f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false }, // 0: sostituito dal modello 3D Blender
    { glm::vec2(1.05f, -0.75f), 0.24f, 1.1f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false }, // 1: 2° nel grande rettangolo centrale
    { glm::vec2(2.80f,  3.15f), 0.24f, 2.2f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // 2: angolo a destra della stanza
    { glm::vec2(-2.80f, -3.15f), 0.24f, 3.3f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // 3: angolo a sinistra della stanza
    { glm::vec2(-2.82f, -2.15f), 0.24f, 4.4f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // 4: 3° rettangolo sul lato sinistro
    { glm::vec2(1.85f,  0.45f), 0.24f, 5.5f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }  // 5: cerchio vicino al rettangolo centrale
};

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

    // Shader per oggetti non illuminati o con texture [Example_08, Slide 05 - pagine 35-42]
    Shader ourShader("shader.vs", "shader.fs");

    // Shader dedicato agli oggetti illuminati [Slide 9.1 - pagine 4-9]
    Shader lightingShader("lighting.vs", "lighting.fs");

    // Shader dedicato al modello 3D importato tramite Assimp [Slide 9.2 - pagina 38]
    Shader modelShader("model.vs", "model.fs");

    // Shader dedicato al testo (text.vs / text.fs) [Slide 9.3 - Text rendering, Shaders]
    Shader textShader("text.vs", "text.fs");
    glm::mat4 textProjection = glm::ortho(0.0f, static_cast<float>(SCR_WIDTH), 0.0f, static_cast<float>(SCR_HEIGHT));
    textShader.use();
    textShader.setMat4("projection", textProjection);
    textShader.setInt("text", 0);

    // Quad unitario: Posizione (3 float) + Coordinate Texture (2 float) + Normale (3 float) [Slide 05 - p. 70]
    float vertices[] = {
        // Posizioni (x, y, z)   // Coord. Texture (s, t)   // Normale (x, y, z)
         0.5f,  0.5f, 0.0f,       1.0f, 1.0f,               0.0f, 0.0f, 1.0f, // In alto a destra
         0.5f, -0.5f, 0.0f,       1.0f, 0.0f,               0.0f, 0.0f, 1.0f, // In basso a destra
        -0.5f, -0.5f, 0.0f,       0.0f, 0.0f,               0.0f, 0.0f, 1.0f, // In basso a sinistra
        -0.5f,  0.5f, 0.0f,       0.0f, 1.0f,               0.0f, 0.0f, 1.0f  // In alto a sinistra
    };

    unsigned int indices[] = { // [Example_04]
        0, 1, 3, // first Triangle
        1, 2, 3  // second Triangle
    };

    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // Attributo 0: posizione (3 float), stride 8 float
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Attributo 1: coordinate texture (2 float), offset 3 float
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Attributo 2: normale (3 float), offset 5 float
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    // Proiezione ortografica con intervallo Z [-10, 10] per contenere il modello 3D durante la rotazione [Slide 06 - pagina 25]
    glm::mat4 projection = glm::ortho(-WORLD_HALF_W, WORLD_HALF_W, -WORLD_HALF_H, WORLD_HALF_H, -10.0f, 10.0f);
    glm::mat4 view = glm::mat4(1.0f);

    ourShader.use();
    ourShader.setMat4("projection", projection);
    ourShader.setMat4("view", view);

    lightingShader.use();
    lightingShader.setMat4("projection", projection);
    lightingShader.setMat4("view", view);

    modelShader.use();
    modelShader.setMat4("projection", projection);
    modelShader.setMat4("view", view);

    // Disegna un quad illuminato con materiale Phong [Slide 9.1 - pagine 37-38, 42]
    auto drawLitQuad = [&](const glm::mat4& modelMat, const glm::vec3& color, float specularStrength, float shininess)
        {
            lightingShader.setMat4("model", modelMat);
            lightingShader.setVec3("material.ambient", color);
            lightingShader.setVec3("material.diffuse", color);
            lightingShader.setVec3("material.specular", glm::vec3(specularStrength));
            lightingShader.setFloat("material.shininess", shininess);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        };

    // Caricamento modello 3D esportato da Blender [Slide 9.2 - pagina 38]
    stbi_set_flip_vertically_on_load(false); // Assimp applica gia' aiProcess_FlipUVs
    Model customItemModel("resources/formaggio/Groviera.obj");

    // Capovolge verticalmente l'immagine caricata per Calcifer [Slide 05 - pagina 87]
    stbi_set_flip_vertically_on_load(true);

    // Generazione e binding della texture GPU di Calcifer [Slide 05 - pagina 65]
    unsigned int calciferTexture;
    glGenTextures(1, &calciferTexture);
    glBindTexture(GL_TEXTURE_2D, calciferTexture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    unsigned char* data = stbi_load("calcifer.png", &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data);
    }
    else
    {
        std::cout << "Failed to load texture" << std::endl;
    }

    // Abilita il Blending per la trasparenza (PNG di Calcifer e testo FreeType) [Slide 04.2 - pagina 40]
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Carica il font TrueType [Slide 9.3 - Text rendering, FreeType]
    if (!initText("Fonts/BlackOpsOne-Regular.ttf"))
    {
        glfwTerminate();
        return -1;
    }

    // Avvio motore audio irrKlang e musica di sottofondo in loop [Slide 9.3 - Sounds, pagina 21]
    soundEngine = irrklang::createIrrKlangDevice();
    if (!soundEngine)
    {
        std::cout << "ERROR::IRRKLANG: Impossibile avviare il motore audio" << std::endl;
    }
    else
    {
        // Secondo parametro = true per riproduzione in loop continuo [Slide 9.3 - Sounds, pagina 21]
        soundEngine->play2D(AUDIO_BGM, true);
    }

    // Il timer parte subito prima del render loop
    gameStartTime = static_cast<float>(glfwGetTime());

    // Render loop [Example_00, Example_02, Slide 04.2 - pagina 19]
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Aggiorna timer e condizioni di vittoria / sconfitta
        if (!gameOver && !gameWon)
        {
            if (fedCount >= static_cast<int>(items.size()))
            {
                gameWon = true;
                if (soundEngine)
                {
                    soundEngine->stopAllSounds();              // Ferma la musica di sottofondo
                    soundEngine->play2D(AUDIO_VICTORY, false); // Riproduzione singola [Slide 9.3 - pagina 22]
                }
                std::cout << "HAI VINTO! Tempo rimasto: " << timeLeft << " s" << std::endl;
            }
            else
            {
                timeLeft = GAME_DURATION - (currentFrame - gameStartTime);
                if (timeLeft <= 0.0f)
                {
                    timeLeft = 0.0f;
                    gameOver = true;
                    if (soundEngine)
                    {
                        soundEngine->stopAllSounds();               // Ferma la musica di sottofondo
                        soundEngine->play2D(AUDIO_GAMEOVER, false); // Riproduzione singola [Slide 9.3 - pagina 22]
                    }
                    std::cout << "GAME OVER! Oggetti dati a Calcifer: " << fedCount << "/" << items.size() << std::endl;
                }
            }
        }

        // Gestione input tastiera [Example_01]
        processInput(window);

        // Pulizia Color Buffer e Depth Buffer (necessario per il modello 3D Assimp) [Example_14]
        glClearColor(0.12f, 0.12f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Pulsazione e intensita' luce di Calcifer [Slide 9.1 - pagina 49]
        float feedBoost = 1.0f + 0.08f * fedCount;
        float pulse = 1.0f + 0.14f * sin(currentFrame * 5.0f);
        glm::vec3 lightPos(hearthPos.x, hearthPos.y, 0.8f);
        glm::vec3 lightColor(1.0f, 0.75f, 0.5f);
        float lightIntensity = pulse * feedBoost;

        lightingShader.use();
        lightingShader.setVec3("light.position", lightPos);
        lightingShader.setVec3("light.ambient", 0.4f * lightColor);
        lightingShader.setVec3("light.diffuse", 2.2f * lightColor * lightIntensity);
        lightingShader.setVec3("light.specular", 0.8f * lightColor * lightIntensity);
        lightingShader.setFloat("light.constant", 1.0f);
        lightingShader.setFloat("light.linear", 0.14f);
        lightingShader.setFloat("light.quadratic", 0.07f);

        glBindVertexArray(VAO);

        // Pavimento illuminato
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::scale(model, glm::vec3(6.4f, 7.2f, 1.0f));
        drawLitQuad(model, glm::vec3(0.24f, 0.23f, 0.22f), 0.05f, 8.0f);

        // Blocchi statici della piantina
        for (const auto& block : roomBlocks)
        {
            model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(block.center.x, block.center.y, 0.0f));
            model = glm::scale(model, glm::vec3(block.size.x, block.size.y, 1.0f));
            drawLitQuad(model, glm::vec3(block.color), 0.15f, 16.0f);
        }

        // Placeholder del caminetto in alto a sinistra
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(hearthSize, hearthSize, 1.0f));
        drawLitQuad(model, glm::vec3(0.38f, 0.35f, 0.33f), 0.3f, 32.0f);

        // Calcifer animato con texture
        ourShader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, calciferTexture);
        ourShader.setBool("useTexture", true);

        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(calciferBaseSize * pulse * feedBoost, calciferBaseSize * pulse * feedBoost, 1.0f));
        ourShader.setMat4("transform", model);
        ourShader.setVec4("ourColor", glm::vec4(1.0f, 0.42f, 0.08f, 1.0f));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        ourShader.setBool("useTexture", false);

        // Oggetti raccoglibili: l'oggetto MODEL_ITEM_INDEX usa il modello 3D Blender, gli altri restano quad illuminati
        lightingShader.use();
        glBindVertexArray(VAO);

        for (size_t i = 0; i < items.size(); i++)
        {
            if (items[i].fedToCalcifer)
                continue;

            glm::vec2 drawPos = items[i].pos;
            float floatOffset = itemFloatOffset(items[i], currentFrame);
            float scaleMult = 1.0f;
            glm::vec4 itemColor = items[i].color;

            if (static_cast<int>(i) == carriedItemIndex)
            {
                drawPos = playerPos + glm::vec2(0.0f, 0.35f);
                scaleMult = 0.8f;
            }
            else if (static_cast<int>(i) == hoveredItemIndex)
            {
                scaleMult = 1.35f;
                itemColor = glm::vec4(1.0f, 0.95f, 0.6f, 1.0f);
            }

            if (static_cast<int>(i) == MODEL_ITEM_INDEX)
            {
                // Abilita lo Z-buffer solo durante il disegno del modello 3D [Example_14]
                glEnable(GL_DEPTH_TEST);

                modelShader.use();
                modelShader.setVec3("light.position", lightPos);
                modelShader.setVec3("light.ambient", 0.4f * lightColor);
                modelShader.setVec3("light.diffuse", 2.2f * lightColor * lightIntensity);
                modelShader.setFloat("light.constant", 1.0f);
                modelShader.setFloat("light.linear", 0.14f);
                modelShader.setFloat("light.quadratic", 0.07f);

                // Evidenzia il modello quando il giocatore e' nel raggio di raccolta
                glm::vec3 tint = (static_cast<int>(i) == hoveredItemIndex)
                    ? glm::vec3(1.35f, 1.25f, 0.95f)
                    : glm::vec3(1.0f);
                modelShader.setVec3("tintColor", tint);

                // Trasformazione geometrica 3D: leggera inclinazione su X + rotazione su Y [Slide 9.2 - pagina 39]
                model = glm::mat4(1.0f);
                model = glm::translate(model, glm::vec3(drawPos.x, drawPos.y + floatOffset, 0.5f));
                model = glm::rotate(model, glm::radians(30.0f), glm::vec3(1.0f, 0.0f, 0.0f));
                model = glm::rotate(model, currentFrame * 2.0f + items[i].phase, glm::vec3(0.0f, 1.0f, 0.0f));
                model = glm::scale(model, glm::vec3(CUSTOM_MODEL_SCALE * scaleMult));
                modelShader.setMat4("model", model);

                customItemModel.Draw(modelShader);

                // Ripristina lo stato OpenGL per continuare a disegnare i quad 2D
                glDisable(GL_DEPTH_TEST);
                glBindTexture(GL_TEXTURE_2D, 0);
                lightingShader.use();
                glBindVertexArray(VAO);
            }
            else
            {
                model = glm::mat4(1.0f);
                model = glm::translate(model, glm::vec3(drawPos.x, drawPos.y + floatOffset, 0.0f));
                model = glm::rotate(model, currentFrame * 2.0f + items[i].phase, glm::vec3(0.0f, 0.0f, 1.0f));
                model = glm::scale(model, glm::vec3(items[i].baseScale * scaleMult, items[i].baseScale * scaleMult, 1.0f));
                drawLitQuad(model, glm::vec3(itemColor), 0.5f, 32.0f);
            }
        }

        // Giocatore
        ourShader.use();
        glBindVertexArray(VAO);
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(playerPos.x, playerPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(playerSize, playerSize, 1.0f));
        ourShader.setMat4("transform", model);
        ourShader.setVec4("ourColor", glm::vec4(0.25f, 0.70f, 0.95f, 1.0f));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Velo scuro semitrasparente a fine partita
        if (gameOver || gameWon)
        {
            model = glm::mat4(1.0f);
            model = glm::scale(model, glm::vec3(2.0f * WORLD_HALF_W + 1.0f, 2.0f * WORLD_HALF_H + 1.0f, 1.0f));
            ourShader.setMat4("transform", model);
            ourShader.setVec4("ourColor", glm::vec4(0.0f, 0.0f, 0.0f, 0.65f));
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // HUD FreeType [Slide 9.3 - Text rendering]
        const float screenH = static_cast<float>(SCR_HEIGHT);
        const float screenW = static_cast<float>(SCR_WIDTH);

        glm::vec3 timerColor = gameWon
            ? glm::vec3(0.35f, 0.90f, 0.35f)
            : (timeLeft <= 10.0f ? glm::vec3(1.0f, 0.25f, 0.20f) : glm::vec3(1.0f));
        RenderText(textShader, "Tempo: " + std::to_string(static_cast<int>(std::ceil(timeLeft))), 20.0f, screenH - 45.0f, 0.8f, timerColor);

        if (gameOver)
        {
            const std::string title = "GAME OVER";
            const std::string score = "Calcifer ha ricevuto " + std::to_string(fedCount) + "/" + std::to_string(items.size()) + " oggetti";
            const std::string hint = "Premi ESC per uscire";

            RenderText(textShader, title, (screenW - TextWidth(title, 2.5f)) * 0.5f, screenH * 0.5f, 2.5f, glm::vec3(0.95f, 0.25f, 0.20f));
            RenderText(textShader, score, (screenW - TextWidth(score, 0.8f)) * 0.5f, screenH * 0.5f - 55.0f, 0.8f, glm::vec3(1.0f, 0.72f, 0.20f));
            RenderText(textShader, hint, (screenW - TextWidth(hint, 0.6f)) * 0.5f, screenH * 0.5f - 95.0f, 0.6f, glm::vec3(0.8f));
        }
        else if (gameWon)
        {
            const std::string title = "HAI VINTO!";
            const std::string info = "Calcifer e' sazio! Tempo rimasto: " + std::to_string(static_cast<int>(std::ceil(timeLeft))) + " s";
            const std::string hint = "Premi ESC per uscire";

            RenderText(textShader, title, (screenW - TextWidth(title, 2.5f)) * 0.5f, screenH * 0.5f, 2.5f, glm::vec3(0.35f, 0.90f, 0.35f));
            RenderText(textShader, info, (screenW - TextWidth(info, 0.8f)) * 0.5f, screenH * 0.5f - 55.0f, 0.8f, glm::vec3(1.0f, 0.72f, 0.20f));
            RenderText(textShader, hint, (screenW - TextWidth(hint, 0.6f)) * 0.5f, screenH * 0.5f - 95.0f, 0.6f, glm::vec3(0.8f));
        }

        // Swap buffers e gestione eventi [Example_00, Slide 04.2 - pagina 21-22]
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Pulizia risorse OpenGL, irrKlang e GLFW
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(ourShader.ID);
    glDeleteProgram(lightingShader.ID);
    glDeleteProgram(modelShader.ID);
    glDeleteProgram(textShader.ID);
    glDeleteVertexArrays(1, &textVAO);
    glDeleteBuffers(1, &textVBO);

    // Elimina il dispositivo irrKlang creato con createIrrKlangDevice() [Slide 9.3 - Sounds, pagina 22]
    if (soundEngine)
        soundEngine->drop();

    glfwTerminate();
    return 0;
}

// Raccoglie l'oggetto se il personaggio e' vicino (World Space)
bool tryPickupProximity()
{
    if (carriedItemIndex != -1) return false;

    for (size_t i = 0; i < items.size(); i++)
    {
        if (!items[i].collected && !items[i].fedToCalcifer)
        {
            float dist = glm::length(playerPos - items[i].pos);
            if (dist < 0.6f)
            {
                carriedItemIndex = static_cast<int>(i);
                items[i].collected = true;

                // Effetto sonoro raccolta oggetto (riproduzione singola) [Slide 9.3 - Sounds, pagina 22]
                if (soundEngine)
                    soundEngine->play2D(AUDIO_PICKUP, false);

                std::cout << "Raccolto oggetto #" << i << std::endl;
                return true;
            }
        }
    }
    return false;
}

// Nutre Calcifer se il personaggio e' vicino al caminetto
bool tryFeedProximity()
{
    if (carriedItemIndex == -1) return false;

    float distCalcifer = glm::length(playerPos - hearthPos);
    if (distCalcifer < 0.8f)
    {
        items[carriedItemIndex].fedToCalcifer = true;
        carriedItemIndex = -1;
        fedCount++;

        // Effetto sonoro deposito a Calcifer (saltato sull'ultimo oggetto per lasciare spazio al suono di vittoria) [Slide 9.3 - Sounds, pagina 22]
        if (soundEngine && fedCount < static_cast<int>(items.size()))
            soundEngine->play2D(AUDIO_DEPOSIT, false);

        std::cout << "Calcifer nutrito! (" << fedCount << "/" << items.size() << ")" << std::endl;
        return true;
    }
    return false;
}

// Gestisce l'azione quando si preme SPAZIO
void handleSpaceAction()
{
    if (carriedItemIndex != -1)
        tryFeedProximity();
    else
        tryPickupProximity();
}

// Evidenzia l'oggetto piu' vicino al personaggio
void updateNearbyItem()
{
    hoveredItemIndex = -1;
    float time = static_cast<float>(glfwGetTime());
    float minDistance = 0.6f;

    for (size_t i = 0; i < items.size(); i++)
    {
        if (items[i].collected || items[i].fedToCalcifer)
            continue;

        glm::vec2 drawPos = items[i].pos + glm::vec2(0.0f, itemFloatOffset(items[i], time));
        float dist = glm::length(playerPos - drawPos);

        if (dist < minDistance)
        {
            minDistance = dist;
            hoveredItemIndex = static_cast<int>(i);
        }
    }
}

// Input tastiera: ESC, WASD con collisione sui 4 muri, SPAZIO [Example_01]
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (gameOver || gameWon)
        return;

    glm::vec2 moveDir(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveDir.y += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveDir.y -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveDir.x -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveDir.x += 1.0f;

    if (glm::length(moveDir) > 0.0f)
    {
        moveDir = glm::normalize(moveDir);
        glm::vec2 nextPos = playerPos + moveDir * playerSpeed * deltaTime;

        // Collisione con i 4 muri perimetrali
        float halfPlayer = playerSize * 0.5f;
        float minX = -3.055f + halfPlayer;
        float maxX = 3.055f - halfPlayer;
        float minY = -3.425f + halfPlayer;
        float maxY = 3.425f - halfPlayer;

        nextPos.x = glm::clamp(nextPos.x, minX, maxX);
        nextPos.y = glm::clamp(nextPos.y, minY, maxY);

        playerPos = nextPos;
    }

    bool spaceDown = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
    if (spaceDown && !spacePressedLastFrame)
    {
        handleSpaceAction();
    }
    spacePressedLastFrame = spaceDown;

    updateNearbyItem();
}

// Callback ridimensionamento finestra [Example_00, Slide 04.2 - pagina 17-18]
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// Carica il font con FreeType e genera una texture GL_RED per i primi 128 caratteri ASCII [Slide 9.3]
bool initText(const std::string& fontPath)
{
    FT_Library ft;
    if (FT_Init_FreeType(&ft))
    {
        std::cout << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
        return false;
    }

    FT_Face face;
    if (FT_New_Face(ft, fontPath.c_str(), 0, &face))
    {
        std::cout << "ERROR::FREETYPE: Failed to load font: " << fontPath << std::endl;
        FT_Done_FreeType(ft);
        return false;
    }

    FT_Set_Pixel_Sizes(face, 0, 48);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    for (unsigned char c = 0; c < 128; c++)
    {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER))
        {
            std::cout << "ERROR::FREETYPE: Failed to load Glyph" << std::endl;
            continue;
        }

        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_RED,
            face->glyph->bitmap.width,
            face->glyph->bitmap.rows,
            0,
            GL_RED,
            GL_UNSIGNED_BYTE,
            face->glyph->bitmap.buffer
        );

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        Character character = {
            texture,
            glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
            glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
            static_cast<unsigned int>(face->glyph->advance.x)
        };
        Characters.insert(std::pair<char, Character>(c, character));
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    glGenVertexArrays(1, &textVAO);
    glGenBuffers(1, &textVBO);
    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return true;
}

// Larghezza in pixel di una stringa per centrarla sullo schermo
float TextWidth(const std::string& text, float scale)
{
    float w = 0.0f;
    for (char c : text)
    {
        auto it = Characters.find(c);
        if (it != Characters.end())
            w += (it->second.Advance >> 6) * scale;
    }
    return w;
}

// Disegna una stringa con FreeType [Slide 9.3 - Text rendering]
void RenderText(Shader& s, const std::string& text, float x, float y, float scale, glm::vec3 color)
{
    s.use();
    s.setVec3("textColor", color);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(textVAO);

    for (char c : text)
    {
        auto it = Characters.find(c);
        if (it == Characters.end())
            continue;
        const Character& ch = it->second;

        float xpos = x + ch.Bearing.x * scale;
        float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;
        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;

        float quad[6][4] = {
            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos,     ypos,     0.0f, 1.0f },
            { xpos + w, ypos,     1.0f, 1.0f },

            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos + w, ypos,     1.0f, 1.0f },
            { xpos + w, ypos + h, 1.0f, 0.0f }
        };

        glBindTexture(GL_TEXTURE_2D, ch.TextureID);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        x += (ch.Advance >> 6) * scale;
    }

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}