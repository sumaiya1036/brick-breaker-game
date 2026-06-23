#include "glad.h"
#include "glfw3.h"
#include "glm/glm/glm.hpp"
#include "glm/glm/gtc/matrix_transform.hpp"
#include "glm/glm/gtc/type_ptr.hpp"

#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

void framebuffer_size_callback(GLFWwindow *window, int width, int height);
void processInput(GLFWwindow *window, float deltaTime);

const char *vertexShaderSource = "#version 330 core\n"
                                 "layout (location = 0) in vec3 aPos;\n"
                                 "uniform mat4 transform;\n"
                                 "void main()\n"
                                 "{\n"
                                 "    gl_Position = transform * vec4(aPos, 1.0);\n"
                                 "}\0";

const char *fragmentShaderSource = "#version 330 core\n"
                                   "out vec4 FragColor;\n"
                                   "uniform vec4 ourColor;\n"
                                   "void main()\n"
                                   "{\n"
                                   "    FragColor = ourColor;\n"
                                   "}\n\0";

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

const float paddleWidth = 0.24f;
const float paddleHeight = 0.05f;
const float paddleY = -0.90f;

const float ballSize = 0.045f;
const float baseBallSpeed = 0.85f;
const int MAX_LEVELS = 3;

const int BRICK_ROWS = 5;
const int BRICK_COLS = 8;
const float brickWidth = 0.20f;
const float brickHeight = 0.08f;
const float brickGapX = 0.02f;
const float brickGapY = 0.025f;
const float brickStartY = 0.78f;

float paddleX = 0.0f;
float ballX = 0.0f;
float ballY = paddleY + paddleHeight * 0.5f + ballSize * 0.5f + 0.02f;
float ballSpeedX = 0.0f;
float ballSpeedY = 0.0f;
float currentBallSpeed = baseBallSpeed;

bool inPlay = false;
bool won = false;
bool gameOver = false;
bool paused = false;
int score = 0;
int brickHitCount = 0;
int lives = 3;
int level = 1;

struct Brick
{
    float x;
    float y;
    bool alive;
    bool strong;
    int hitsRemaining;
    glm::vec3 color;
};

std::vector<Brick> bricks;

static inline float randomRange(float minV, float maxV)
{
    float t = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    return minV + (maxV - minV) * t;
}

static inline bool isCollidingSquareRect(float sx, float sy, float sSize, float rx, float ry, float rw, float rh)
{
    float dx = std::fabs(sx - rx);
    float dy = std::fabs(sy - ry);
    return (dx < (rw * 0.5f + sSize * 0.5f) && dy < (rh * 0.5f + sSize * 0.5f));
}

void resetBall(bool launchNow)
{
    ballX = paddleX;
    ballY = paddleY + paddleHeight * 0.5f + ballSize * 0.5f + 0.02f;
    currentBallSpeed = baseBallSpeed * (1.0f + 0.12f * static_cast<float>(level - 1));

    if (launchNow)
    {
        float dirX = randomRange(-0.9f, 0.9f);
        ballSpeedX = dirX * currentBallSpeed;
        ballSpeedY = currentBallSpeed;
        inPlay = true;
    }
    else
    {
        ballSpeedX = 0.0f;
        ballSpeedY = 0.0f;
        inPlay = false;
    }
}

void initBricks(int levelNum)
{
    bricks.clear();
    bricks.reserve(BRICK_ROWS * BRICK_COLS);

    float totalWidth = BRICK_COLS * brickWidth + (BRICK_COLS - 1) * brickGapX;
    float startX = -totalWidth * 0.5f + brickWidth * 0.5f;

    int activeRows = BRICK_ROWS;
    if (levelNum <= 1)
    {
        activeRows = 3; // Fewer bricks on level 1.
    }
    else if (levelNum == 2)
    {
        activeRows = 4; // Medium bricks on level 2.
    }

    for (int r = 0; r < BRICK_ROWS; ++r)
    {
        for (int c = 0; c < BRICK_COLS; ++c)
        {
            Brick b;
            b.x = startX + c * (brickWidth + brickGapX);
            b.y = brickStartY - r * (brickHeight + brickGapY);
            b.alive = (r < activeRows);
            b.strong = ((r + c + levelNum) % 4 == 0);
            b.hitsRemaining = b.strong ? 2 : 1;
            b.color = glm::vec3(
                randomRange(0.3f, 0.9f),
                randomRange(0.3f, 0.9f),
                randomRange(0.4f, 0.95f));
            bricks.push_back(b);
        }
    }
}

void startNewGame()
{
    score = 0;
    brickHitCount = 0;
    lives = 3;
    level = 1;
    won = false;
    gameOver = false;
    paused = false;
    paddleX = 0.0f;
    initBricks(level);
    resetBall(false);
}

int main()
{
    srand(static_cast<unsigned int>(time(NULL)));

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Brick Breaker", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD\n";
        return -1;
    }

    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
    }

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n"
                  << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    float vertices[] = {
        0.5f, 0.5f, 0.0f,
        0.5f, -0.5f, 0.0f,
        -0.5f, -0.5f, 0.0f,
        0.5f, 0.5f, 0.0f,
        -0.5f, -0.5f, 0.0f,
        -0.5f, 0.5f, 0.0f};

    unsigned int VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    glEnableVertexAttribArray(0);

    glUseProgram(shaderProgram);
    int transformLoc = glGetUniformLocation(shaderProgram, "transform");
    int colorLoc = glGetUniformLocation(shaderProgram, "ourColor");

    auto drawRect = [&](const glm::vec3 &pos, const glm::vec2 &size, const glm::vec4 &color)
    {
        glm::mat4 t = glm::translate(glm::mat4(1.0f), pos);
        t = glm::scale(t, glm::vec3(size.x, size.y, 1.0f));
        glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(t));
        glUniform4f(colorLoc, color.r, color.g, color.b, color.a);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    };

    startNewGame();

    float lastFrame = 0.0f;
    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window, deltaTime);

        static bool pPressed = false;
        bool pNow = (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS);
        if (pNow && !pPressed && !won && !gameOver)
        {
            paused = !paused;
        }
        pPressed = pNow;

        static bool spacePressed = false;
        bool spaceNow = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
        if (spaceNow && !spacePressed)
        {
            if (won || gameOver)
            {
                startNewGame();
                resetBall(true);
            }
            else if (!inPlay && !paused)
            {
                resetBall(true);
            }
        }
        spacePressed = spaceNow;

        if (!won && !gameOver && !paused && inPlay)
        {
            float halfBall = ballSize * 0.5f;
            float leftLimit = -1.0f + halfBall;
            float rightLimit = 1.0f - halfBall;
            float topLimit = 1.0f - halfBall;

            ballX += ballSpeedX * deltaTime;
            ballY += ballSpeedY * deltaTime;

            if (ballX < leftLimit)
            {
                ballX = leftLimit;
                ballSpeedX = std::fabs(ballSpeedX);
            }
            if (ballX > rightLimit)
            {
                ballX = rightLimit;
                ballSpeedX = -std::fabs(ballSpeedX);
            }
            if (ballY > topLimit)
            {
                ballY = topLimit;
                ballSpeedY = -std::fabs(ballSpeedY);
            }

            if (ballY < -1.0f - halfBall)
            {
                lives -= 1;
                if (lives <= 0)
                {
                    gameOver = true;
                    inPlay = false;
                    ballSpeedX = 0.0f;
                    ballSpeedY = 0.0f;
                }
                else
                {
                    resetBall(false);
                }
            }

            if (isCollidingSquareRect(ballX, ballY, ballSize, paddleX, paddleY, paddleWidth, paddleHeight) && ballSpeedY < 0.0f)
            {
                ballY = paddleY + paddleHeight * 0.5f + halfBall;
                float offset = (ballX - paddleX) / (paddleWidth * 0.5f);
                if (offset < -1.0f)
                    offset = -1.0f;
                if (offset > 1.0f)
                    offset = 1.0f;
                ballSpeedX = offset * currentBallSpeed;
                ballSpeedY = std::fabs(ballSpeedY);
            }

            for (size_t i = 0; i < bricks.size(); ++i)
            {
                Brick &b = bricks[i];
                if (!b.alive)
                {
                    continue;
                }

                if (!isCollidingSquareRect(ballX, ballY, ballSize, b.x, b.y, brickWidth, brickHeight))
                {
                    continue;
                }

                b.hitsRemaining -= 1;
                if (b.hitsRemaining <= 0)
                {
                    b.alive = false;
                    score += 1;
                    brickHitCount += 1;
                }

                float dx = ballX - b.x;
                float dy = ballY - b.y;
                float px = (brickWidth * 0.5f + ballSize * 0.5f) - std::fabs(dx);
                float py = (brickHeight * 0.5f + ballSize * 0.5f) - std::fabs(dy);

                if (px < py)
                {
                    ballSpeedX = -ballSpeedX;
                }
                else
                {
                    ballSpeedY = -ballSpeedY;
                }

                if (brickHitCount % 4 == 0)
                {
                    currentBallSpeed *= 1.05f;
                    if (ballSpeedX > 0.0f)
                        ballSpeedX = std::fabs(ballSpeedX) * 1.05f;
                    if (ballSpeedX < 0.0f)
                        ballSpeedX = -std::fabs(ballSpeedX) * 1.05f;
                    if (ballSpeedY > 0.0f)
                        ballSpeedY = std::fabs(ballSpeedY) * 1.05f;
                    if (ballSpeedY < 0.0f)
                        ballSpeedY = -std::fabs(ballSpeedY) * 1.05f;
                }

                break;
            }

            bool anyAlive = false;
            for (size_t i = 0; i < bricks.size(); ++i)
            {
                if (bricks[i].alive)
                {
                    anyAlive = true;
                    break;
                }
            }

            if (!anyAlive)
            {
                if (level < MAX_LEVELS)
                {
                    level += 1;
                    initBricks(level);
                    resetBall(false);
                    paused = false;
                }
                else
                {
                    won = true;
                    inPlay = false;
                    ballSpeedX = 0.0f;
                    ballSpeedY = 0.0f;
                }
            }
        }

        if (!inPlay && !won && !gameOver)
        {
            ballX = paddleX;
            ballY = paddleY + paddleHeight * 0.5f + ballSize * 0.5f + 0.02f;
        }

        std::string title;
        if (won)
        {
            title = "Brick Breaker | Lvl: " + std::to_string(level) + " | Lives: " + std::to_string(lives) + " | Score: " + std::to_string(score) + " | YOU WIN! [SPACE restart]";
        }
        else if (gameOver)
        {
            title = "Brick Breaker | Lvl: " + std::to_string(level) + " | Lives: 0 | Score: " + std::to_string(score) + " | GAME OVER [SPACE restart]";
        }
        else if (paused)
        {
            title = "Brick Breaker | Lvl: " + std::to_string(level) + " | Lives: " + std::to_string(lives) + " | Score: " + std::to_string(score) + " | PAUSED [P resume]";
        }
        else if (inPlay)
        {
            title = "Brick Breaker | Lvl: " + std::to_string(level) + " | Lives: " + std::to_string(lives) + " | Score: " + std::to_string(score) + " | [P pause]";
        }
        else
        {
            title = "Brick Breaker | Lvl: " + std::to_string(level) + " | Lives: " + std::to_string(lives) + " | Score: " + std::to_string(score) + " | [SPACE launch, P pause]";
        }
        glfwSetWindowTitle(window, title.c_str());

        glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);

        drawRect(glm::vec3(paddleX, paddleY, 0.0f), glm::vec2(paddleWidth, paddleHeight), glm::vec4(0.20f, 0.65f, 0.95f, 1.0f));

        for (size_t i = 0; i < bricks.size(); ++i)
        {
            const Brick &b = bricks[i];
            if (!b.alive)
            {
                continue;
            }

            glm::vec4 brickColor;
            if (b.strong && b.hitsRemaining == 2)
            {
                brickColor = glm::vec4(0.85f, 0.35f, 0.20f, 1.0f);
            }
            else if (b.strong && b.hitsRemaining == 1)
            {
                brickColor = glm::vec4(0.96f, 0.72f, 0.22f, 1.0f);
            }
            else
            {
                brickColor = glm::vec4(b.color, 1.0f);
            }

            drawRect(glm::vec3(b.x, b.y, 0.0f), glm::vec2(brickWidth, brickHeight), brickColor);
        }

        drawRect(glm::vec3(ballX, ballY, 0.0f), glm::vec2(ballSize, ballSize), glm::vec4(0.95f, 0.95f, 0.95f, 1.0f));

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window, float deltaTime)
{
    float paddleSpeed = 1.4f * deltaTime;

    if ((glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) && paddleX - paddleWidth * 0.5f > -1.0f)
    {
        paddleX -= paddleSpeed;
    }

    if ((glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) && paddleX + paddleWidth * 0.5f < 1.0f)
    {
        paddleX += paddleSpeed;
    }

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, true);
    }
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    (void)window;
    glViewport(0, 0, width, height);
}
