#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <chrono>
#include <thread>
#include <deque>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define gravitational_constant 0.01f

class Vector2D {
public:
    float x;
    float y;

    Vector2D(float _x = 0.0f, float _y = 0.0f) {
        x = _x;
        y = _y;
    }

    void add(float _x, float _y) {
        x += _x;
        y += _y;
    }

    void addV(const Vector2D& v) {
        x += v.x;
        y += v.y;
    }

    void sub(const Vector2D& v) {
        x -= v.x;
        y -= v.y;
    }

    void multiply(float mult) {
        x *= mult;
        y *= mult;
    }

    void divide(float div) {
        if (div == 0.0f) {
            setRandom(1.0f);
            return;
        }
        x /= div;
        y /= div;
    }

    float get_length() {
        return std::sqrt(x * x + y * y);
    }

    void normalize() {
        float vector_leng = std::sqrt(x * x + y * y);
        if (vector_leng == 0.0f) {
            x = 0.0f;
            y = 0.0f;
            return;
        }
        x = x / vector_leng;
        y = y / vector_leng;
    }

    void setMagnitude(float mag) {
        normalize();
        multiply(mag);
    }

    float distance(const Vector2D& v) {
        float temp1 = x - v.x;
        float temp2 = y - v.y;
        return std::sqrt(temp1 * temp1 + temp2 * temp2);
    }

    void setRandom(float power) {
        float randomX = ((float)rand() / (float)RAND_MAX) * 2.0f * power - power;
        float randomY = ((float)rand() / (float)RAND_MAX) * 2.0f * power - power;
        x = randomX;
        y = randomY;
    }

    void limit(float limited) {
        if (get_length() > limited) {
            normalize();
            multiply(limited);
        }
    }

    Vector2D clone() {
        return Vector2D(x, y);
    }

    void printVector() {
        std::cout << "x: " << x << " / y : " << y << std::endl;
    }
};

void drawCircle(float radio, int segmentos, float pos[2]) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(pos[0], pos[1]);
    for (int i = 0; i <= segmentos; i++) {
        float angulo = i * 2.0f * M_PI / segmentos;
        float x = radio * cosf(angulo);
        float y = radio * sinf(angulo);
        glVertex2f(x + pos[0], y + pos[1]);
    }
    glEnd();
}

class particle{
public:
    float mass;
    Vector2D position;
    Vector2D velocity;
    Vector2D aceleration;
    // float aceleration[2];
    float radius = .005f;
    bool active = true;
    bool isStatic = false;
    std::deque<Vector2D> trail;
    particle(float pos[2]) {
        position.x = pos[0];
        position.y = pos[1];
    }
    void computeGravity(std::vector<particle>& particles) {
        float g_x = 0;
        float g_y = 0;
        for (particle& particle_inst : particles) {
            if (&particle_inst == this || !&particle_inst.active) continue;
            float d = position.distance(particle_inst.position);
            if (d > 0.001f) {
                if (d < (radius + particle_inst.radius)) {
                    particle_inst.velocity = Vector2D(0, 0);
                    float area = ((radius * radius) + (particle_inst.radius * particle_inst.radius));
                    radius = std::sqrt(area);
                    mass += particle_inst.mass;
                    velocity.x -= particle_inst.velocity.x;
                    velocity.y -= particle_inst.velocity.y;
                    // radius += particle_inst.radius;
                    particle_inst.mass = 0;
                    particle_inst.radius = 0;
                    continue;
                }
                float softening = 0.0f;
                float g = (gravitational_constant * particle_inst.mass) / (d * d + softening);

                float dirX = (particle_inst.position.x - position.x) / d;
                float dirY = (particle_inst.position.y - position.y) / d;

                g_x += dirX * g;
                g_y += dirY * g;
            }
        }
        aceleration.x = g_x;
        aceleration.y = g_y;
    }
    void resolveCollisions(std::vector<particle>& particles) {
        for (particle& other : particles) {
            if (&other == this || !&other.active) continue;
            if (&other.isStatic) continue;
            // if (&other.mass != &this->mass) { continue; }

            float d = position.distance(other.position);
            if (d < (radius + other.radius)) {
                if (mass >= other.mass) {
                    float totalMass = mass + other.mass;

                    float newVelocityX = (velocity.x * mass + other.velocity.x * other.mass) / totalMass;
                    float newVelocityY = (velocity.y * mass + other.velocity.y * other.mass) / totalMass;

                    float area = (radius * radius) + (other.radius * other.radius);
                    radius = std::sqrt(area);
                    mass = totalMass;
                    velocity.x = newVelocityX;
                    velocity.y = newVelocityY;

                    other.active = false;
                }
            }
        }
    }

    void updateAndRender(float delta) {
        if (!active) return;

        if (isStatic) {
            float poss[2] = { position.x, position.y };
            glColor3f(1.0f, 1.0f, 1.0f);
            drawCircle(radius, 30, poss);
            return;
        }

        velocity.x += aceleration.x * delta;
        velocity.y += aceleration.y * delta;
        position.x += velocity.x * delta;
        position.y += velocity.y * delta;

        trail.push_back(position);
        if (trail.size() > 100) {
            trail.pop_front();
        }

        glBegin(GL_LINE_STRIP);
        for (size_t i = 0; i < trail.size(); ++i) {
            float alpha = (float)i / (float)trail.size();
            glColor4f(0.0f, 0.8f, 1.0f, alpha);
            glVertex2f(trail[i].x, trail[i].y);
        }
        glEnd();

        float limite = 0.95f;
        if (position.x > limite) { position.x = limite;  velocity.x *= -1.0f; }
        if (position.x < -limite) { position.x = -limite; velocity.x *= -1.0f; }
        if (position.y > limite) { position.y = limite;  velocity.y *= -1.0f; }
        if (position.y < -limite) { position.y = -limite; velocity.y *= -1.0f; }

        float velo_max = 1.5f;
        if (velocity.get_length() > velo_max) {
            velocity.limit(velo_max);
        }

        float poss[2] = { position.x, position.y };
        glColor3f(1.0f, 1.0f, 1.0f); 
        drawCircle(radius, 30, poss);
    }
};

float getRandomValue(float rango) {
    return ((float)rand() / (float)RAND_MAX) * (2.0f * rango) - rango;
}

float getOrbitalVelocity(particle& centralBody, particle& orbitingBody) {
    Vector2D pos1 = centralBody.position;
    Vector2D pos2 = orbitingBody.position;
    float distance = pos1.distance(pos2);

    if (distance <= 0.0001f) {
        return 0.0f;
    }
    return std::sqrt((gravitational_constant * centralBody.mass) / distance);
}

void setPosition(float newmass, particle& part, Vector2D pos) {
    part.mass = newmass;
    part.velocity.multiply(0);
    part.position = pos;
}

std::vector<particle>* globalParticlesPtr = nullptr;
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            double xpos, ypos;
            glfwGetCursorPos(window, &xpos, &ypos);

            int width, height;
            glfwGetWindowSize(window, &width, &height);

            float openGL_X = (2.0f * (float)xpos) / width - 1.0f;
            float openGL_Y = 1.0f - (2.0f * (float)ypos) / height;

            float pos[2] = { openGL_X, openGL_Y };
            particle newP(pos);

            newP.velocity = Vector2D(0.0f, 0.0f);
            newP.mass = 50;
            newP.radius = 0.01f;
            newP.isStatic = true;

            if (globalParticlesPtr != nullptr) {
                globalParticlesPtr->push_back(newP);
            }
        }
        else if (action == GLFW_RELEASE) {
            if (globalParticlesPtr != nullptr) {
                std::vector<particle>& pts = *globalParticlesPtr;

                for (int i = (int)pts.size() - 1; i >= 0; i--) {
                    if (pts[i].isStatic) {
                        pts.erase(pts.begin() + i);
                    }
                }
            }
        }
    }
}
int main()
{
    if (!glfwInit()) {
        return -1;
    }
    // wtf
    // std::srand(std::time(NULL));

    std::vector<particle> listParticles;
    for (int i = 0; i < 10; i++) {
        float randomX = getRandomValue(0.8f);
        float randomY = getRandomValue(0.8f);
        float randomXVel = ((float)rand() / (float)RAND_MAX) * 1.6f - 0.8f;
        float randomYVel = ((float)rand() / (float)RAND_MAX) * 1.6f - 0.8f;

        float posInicial[2] = { randomX, randomY };

        particle newPart(posInicial);
        Vector2D velocity = Vector2D(0, 0);
        velocity.setRandom(1);
        velocity.normalize();
        velocity.multiply(.4f);
        newPart.velocity = velocity;

        newPart.mass = 1;

        listParticles.push_back(newPart);
    }

    // sistema solar
    /*setPosition(50, listParticles[0], Vector2D(0, 0));
    listParticles[1].position = Vector2D(0, .6f);
    listParticles[2].position = Vector2D(0, -.3f);
    float velCircular1 = getOrbitalVelocity(listParticles[0], listParticles[1]);
    float velCircular2 = getOrbitalVelocity(listParticles[0], listParticles[2]);
    listParticles[1].velocity = Vector2D(velCircular1, 0);
    listParticles[2].velocity = Vector2D(-velCircular2, 0);*/

    // distribucion random
    listParticles[0].mass = 10.0f;

    

    GLFWwindow* window = glfwCreateWindow(1200, 1200, "Hello World", NULL, NULL);;
    const double FPS_DESEADOS = 120.0;
    const double DURACION_FRAME_IDEAL = 1.0 / FPS_DESEADOS;

    if (!window) {
        glfwTerminate();
        return -1;
    }

    globalParticlesPtr = &listParticles;

    glfwMakeContextCurrent(window);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSwapInterval(1);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    auto timeBefore = std::chrono::high_resolution_clock::now();
    float deltaTime = 0.0f;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    while (!glfwWindowShouldClose(window)) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> difference = currentTime - timeBefore;
        deltaTime = (float)difference.count(); 
        timeBefore = currentTime;

        auto initTime = std::chrono::high_resolution_clock::now();
        glClear(GL_COLOR_BUFFER_BIT);

        for (particle& p : listParticles) {
            p.computeGravity(listParticles);
        }

        // 2. Resolver colisiones/fusiones
        for (particle& p : listParticles) {
            p.resolveCollisions(listParticles);
        }

        // 3. Mover y renderizar las que queden vivas
        for (particle& p : listParticles) {
            p.updateAndRender(deltaTime);
        }
        listParticles.erase(
            std::remove_if(listParticles.begin(), listParticles.end(), [](const particle& p) { return !p.active; }),
            listParticles.end()
        );
        // render();
        //glColor3f(1.0f, 0.0f, 0.0f); 
        //for (particle& p : listParticles) {
            //p.update(deltaTime, listParticles);
        //}

        glfwSwapBuffers(window);
        glfwPollEvents();

        auto endedTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> timeElapse = endedTime - initTime;

        if (timeElapse.count() < DURACION_FRAME_IDEAL) {
            double tiempoEspera = DURACION_FRAME_IDEAL - timeElapse.count();
            std::this_thread::sleep_for(std::chrono::duration<double>(tiempoEspera));
        }
    }

    glfwTerminate();
    return 0;
}
