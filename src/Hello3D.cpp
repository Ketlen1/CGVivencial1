#include <iostream>
#include <string>
#include <assert.h>
#include <fstream>
#include <sstream>
#include <vector>

using namespace std;

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace glm;

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mode);
int setupShader();
void applyRotation(glm::mat4& model, float angle, bool rotateX, bool rotateY, bool rotateZ);
int loadSimpleOBJ(string filePATH, int &nVertices);

const GLuint WIDTH = 1000, HEIGHT = 1000;

const GLchar* vertexShaderSource = "#version 450\n"
"layout (location = 0) in vec3 position;\n"
"layout (location = 1) in vec3 color;\n"
"uniform mat4 model;\n"
"out vec3 finalColor;\n"
"void main()\n"
"{\n"
"gl_Position = model * vec4(position, 1.0);\n"
"finalColor = color;\n"
"}\0";

const GLchar* fragmentShaderSource = "#version 450\n"
"in vec3 finalColor;\n"
"out vec4 color;\n"
"void main()\n"
"{\n"
"color = vec4(finalColor, 1.0);\n"
"}\n\0";

// ── Struct do objeto 3D ───────────────────────────────────────────────────────
struct OBJ3D {
    GLuint VAO;
    int nVertices;
    glm::vec3 position;
    glm::vec3 scale;
    bool rotateX, rotateY, rotateZ;

    OBJ3D(GLuint vao, int nVerts, glm::vec3 pos)
        : VAO(vao), nVertices(nVerts), position(pos),
          scale(glm::vec3(0.3f)),
          rotateX(false), rotateY(false), rotateZ(false) {}
};

vector<OBJ3D> objetos;
int objetoSelecionado = 0;

int main()
{
    glfwInit();
    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Ola 3D -- Ketlen!", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        std::cout << "Failed to initialize GLAD" << std::endl;

    const GLubyte* renderer = glGetString(GL_RENDERER);
    const GLubyte* version = glGetString(GL_VERSION);
    cout << "Renderer: " << renderer << endl;
    cout << "OpenGL version supported " << version << endl;

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    glViewport(0, 0, width, height);

    GLuint shaderID = setupShader();

    int nVertices;
    GLuint vao = loadSimpleOBJ("../assets/Modelos3D/Cube.obj", nVertices);

    objetos.push_back(OBJ3D(vao, nVertices, glm::vec3(-0.5f, 0.0f, 0.0f)));

    GLuint vao1 = loadSimpleOBJ("../assets/Modelos3D/Suzanne.obj", nVertices);
    cout << "Suzanne nVertices: " << nVertices << " VAO: " << vao1 << endl;
    objetos.push_back(OBJ3D(vao1, nVertices, glm::vec3(0.5f, 0.0f, 0.0f)));

    glUseProgram(shaderID);
    GLint modelLoc = glGetUniformLocation(shaderID, "model");
    glEnable(GL_DEPTH_TEST);

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float angle = (GLfloat)glfwGetTime();

        for (int i = 0; i < (int)objetos.size(); i++)
        {
            OBJ3D& obj = objetos[i];

            glm::mat4 model = glm::mat4(1);
            model = glm::translate(model, obj.position);
            applyRotation(model, angle, obj.rotateX, obj.rotateY, obj.rotateZ);
            model = glm::scale(model, obj.scale);

            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
            glBindVertexArray(obj.VAO);
            glDrawArrays(GL_TRIANGLES, 0, obj.nVertices);
        }

        glBindVertexArray(0);
        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (action != GLFW_PRESS) return;

    OBJ3D& obj = objetos[objetoSelecionado];

    if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, GL_TRUE);

    // Seleciona próximo objeto
    if (key == GLFW_KEY_TAB) {
        objetoSelecionado = (objetoSelecionado + 1) % objetos.size();
        cout << "Objeto selecionado: " << objetoSelecionado << endl;
    }

    // Rotação
    if (key == GLFW_KEY_X) { obj.rotateX = true;  obj.rotateY = false; obj.rotateZ = false; }
    if (key == GLFW_KEY_Y) { obj.rotateX = false; obj.rotateY = true;  obj.rotateZ = false; }
    if (key == GLFW_KEY_Z) { obj.rotateX = false; obj.rotateY = false; obj.rotateZ = true;  }

    // Translação
    if (key == GLFW_KEY_D) obj.position.x += 0.1f;
    if (key == GLFW_KEY_A) obj.position.x -= 0.1f;
    if (key == GLFW_KEY_W) obj.position.y += 0.1f;
    if (key == GLFW_KEY_S) obj.position.y -= 0.1f;
    if (key == GLFW_KEY_I) obj.position.z += 0.1f;
    if (key == GLFW_KEY_J) obj.position.z -= 0.1f;

    // Escala uniforme — mesmas teclas do código original
    if (key == 92)                     { if(obj.scale.x < 0.8f) obj.scale += glm::vec3(0.1f); }
    if (key == GLFW_KEY_RIGHT_BRACKET) { if(obj.scale.x > 0.2f) obj.scale -= glm::vec3(0.1f); }
}

void applyRotation(glm::mat4& model, float angle, bool rotateX, bool rotateY, bool rotateZ)
{
    if (rotateX)      model = glm::rotate(model, angle, glm::vec3(1.0f, 0.0f, 0.0f));
    else if (rotateY) model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
    else if (rotateZ) model = glm::rotate(model, angle, glm::vec3(0.0f, 0.0f, 1.0f));
}

int setupShader()
{
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    GLint success; GLchar infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(vertexShader, 512, NULL, infoLog); cout << "VERTEX ERROR: " << infoLog << endl; }

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog); cout << "FRAGMENT ERROR: " << infoLog << endl; }

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) { glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog); cout << "LINK ERROR: " << infoLog << endl; }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return shaderProgram;
}

int loadSimpleOBJ(string filePATH, int &nVertices)
{
    std::vector<glm::vec3> vertices;
    std::vector<glm::vec2> texCoords;
    std::vector<glm::vec3> normals;
    std::vector<GLfloat> vBuffer;

    std::ifstream arqEntrada(filePATH.c_str());
    if (!arqEntrada.is_open()) {
        std::cerr << "Erro ao tentar ler o arquivo " << filePATH << std::endl;
        return -1;
    }

    std::string line;
    while (std::getline(arqEntrada, line)) {
        std::istringstream ssline(line);
        std::string word;
        ssline >> word;

        if (word == "v") {
            glm::vec3 vertice;
            ssline >> vertice.x >> vertice.y >> vertice.z;
            vertices.push_back(vertice);
        } else if (word == "vt") {
            glm::vec2 vt;
            ssline >> vt.s >> vt.t;
            texCoords.push_back(vt);
        } else if (word == "vn") {
            glm::vec3 normal;
            ssline >> normal.x >> normal.y >> normal.z;
            normals.push_back(normal);
        } else if (word == "f") {
            while (ssline >> word) {
                int vi = 0, ti = 0, ni = 0;
                std::istringstream ss(word);
                std::string index;

                if (std::getline(ss, index, '/')) vi = !index.empty() ? std::stoi(index) - 1 : 0;
                if (std::getline(ss, index, '/')) ti = !index.empty() ? std::stoi(index) - 1 : 0;
                if (std::getline(ss, index))      ni = !index.empty() ? std::stoi(index) - 1 : 0;

                vBuffer.push_back(vertices[vi].x);
                vBuffer.push_back(vertices[vi].y);
                vBuffer.push_back(vertices[vi].z);

                vBuffer.push_back(abs(normals[ni].x));
                vBuffer.push_back(abs(normals[ni].y));
                vBuffer.push_back(abs(normals[ni].z));
            }
        }
    }
    arqEntrada.close();

    GLuint VBO, VAO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vBuffer.size() * sizeof(GLfloat), vBuffer.data(), GL_STATIC_DRAW);

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(GLfloat), (GLvoid*)(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    nVertices = vBuffer.size() / 6;
    return VAO;
}