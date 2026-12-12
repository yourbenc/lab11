#include <iostream>
#include <vector>
#include <cmath>
#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <windows.h>

void CheckGlError(const char* operation)
{
    GLenum err = glGetError();
    while (err != GL_NO_ERROR)
    {
        std::cerr << "[OpenGL Error] После " << operation
            << ": 0x" << std::hex << err << std::dec << std::endl;
        err = glGetError();
    }
}

void ShaderLog(unsigned int shader)
{
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        std::vector<char> infoLog(infologLen);
        int charsWritten = 0;
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cerr << "[Shader]: " << infoLog.data() << std::endl;
    }
}

void ProgramLog(unsigned int program)
{
    int infologLen = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        std::vector<char> infoLog(infologLen);
        int charsWritten = 0;
        glGetProgramInfoLog(program, infologLen, &charsWritten, infoLog.data());
        std::cerr << "[Program]: " << infoLog.data() << std::endl;
    }
}

GLuint CompileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        ShaderLog(shader);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint CreateShaderProgram(GLuint vert, GLuint frag)
{
    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        ProgramLog(program);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

const char* vertexShaderSource = R"glsl(
#version 330 core
layout(location = 0) in vec3 aPos;
void main()
{
    gl_Position = vec4(aPos, 1.0);
}
)glsl";

const char* fragmentShaderSource = R"glsl(
#version 330 core
out vec4 FragColor;
void main()
{
    FragColor = vec4(0.20, 0.60, 0.90, 1.0);
}
)glsl";

struct Figure
{
    std::vector<float> vertices;
    GLenum       mode;
    GLsizei      count;
    const char* name;
};

std::vector<float> makeRegularPolygonFan(float cx, float cy, float radius, int n)
{
    std::vector<float> verts;
    verts.push_back(cx);
    verts.push_back(cy);
    verts.push_back(0.0f);

    for (int i = 0; i <= n; ++i)
    {
        float angle = 2.0f * 3.14159265358979323846f * i / n;
        verts.push_back(cx + radius * std::cos(angle));
        verts.push_back(cy + radius * std::sin(angle));
        verts.push_back(0.0f);
    }
    return verts;
}

std::vector<float> makeQuad(float cx, float cy, float size)
{
    float h = size * 0.5f;
    std::vector<float> verts = {
        cx - h, cy - h, 0.0f,
        cx + h, cy - h, 0.0f,
        cx - h, cy + h, 0.0f,
        cx + h, cy - h, 0.0f,
        cx + h, cy + h, 0.0f,
        cx - h, cy + h, 0.0f
    };
    return verts;
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;

    sf::Window window(sf::VideoMode({ 800, 600 }, 32), "Lab 11",
        sf::State::Windowed, settings);

    window.setVerticalSyncEnabled(true);
    CheckGlError("SFML window creation");

    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK)
    {
        std::cerr << "Ошибка инициализации GLEW: "
            << glewGetErrorString(glewErr) << std::endl;
        return -1;
    }
    std::cout << "OpenGL версия: " << glGetString(GL_VERSION) << std::endl;
    CheckGlError("glewInit");

    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    GLuint shaderProgram = CreateShaderProgram(vertexShader, fragmentShader);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    CheckGlError("shader program creation");

    std::vector<Figure> figures;

    figures.push_back({makeQuad(-0.6f,  0.0f, 0.4f), GL_TRIANGLES, 6, "Четырехугольник"});

    std::vector<float> fanVerts = makeRegularPolygonFan(0.2f, 0.0f, 0.4f, 8);
    figures.push_back({
        fanVerts,
        GL_TRIANGLE_FAN,
        static_cast<GLsizei>(fanVerts.size() / 3),
        "Веер"
        });

    std::vector<float> pentVerts = makeRegularPolygonFan(-0.2f, -0.6f, 0.35f, 5);
    figures.push_back({
        pentVerts,
        GL_TRIANGLE_FAN,
        static_cast<GLsizei>(pentVerts.size() / 3),
        "Пятиугольник"
        });

    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    CheckGlError("glGenVertexArrays / glGenBuffers");

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    std::vector<float> allVertices;
    std::vector<GLsizei> offsets;
    std::vector<GLsizei> counts;
    std::vector<GLenum> modes;

    size_t offset = 0;
    for (const auto& fig : figures)
    {
        offsets.push_back(static_cast<GLsizei>(offset));
        counts.push_back(fig.count);
        modes.push_back(fig.mode);
        allVertices.insert(allVertices.end(), fig.vertices.begin(), fig.vertices.end());
        offset += fig.vertices.size();
    }

    glBufferData(GL_ARRAY_BUFFER,
        allVertices.size() * sizeof(float),
        allVertices.data(),
        GL_STATIC_DRAW);
    CheckGlError("glBufferData");

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    CheckGlError("glVertexAttribPointer / glEnableVertexAttribArray");

    glBindVertexArray(0);

    std::cout << "Закройте окно для выхода." << std::endl;

    bool running = true;
    while (running)
    {
        while (auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;
        }

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        CheckGlError("glClear");

        glUseProgram(shaderProgram);
        glBindVertexArray(VAO);

        for (size_t i = 0; i < figures.size(); ++i)
        {
            glDrawArrays(modes[i], offsets[i] / 3, counts[i]);
            CheckGlError(("glDrawArrays " + std::string(figures[i].name)).c_str());
        }

        glBindVertexArray(0);
        glUseProgram(0);

        window.display();
    }

    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    glDeleteProgram(shaderProgram);
    CheckGlError("cleanup");

    return 0;
}
