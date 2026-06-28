#include <GL/glut.h>
#include <cmath>
#include <vector>

const float PI = 3.14159265358979;
const float C = 1.0;

struct BlackHole {
    float x, y;
    float mass;
    float rs;

    void draw() {
        glColor3f(0.0, 0.0, 0.0);
        glBegin(GL_POLYGON);
        for (int i = 0; i < 360; i++) {
            float angle = i * PI / 180.0;
            glVertex2f(x + cos(angle) * rs, y + sin(angle) * rs);
        }
        glEnd();
    }

    void drawGlow() {
        int rings = 80;
        for (int i = rings; i > 0; i--) {
            float ratio = (float)i / rings;
            float radius = rs * (1.0 + ratio * 2.5);
            float alpha = (1.0 - ratio) * 0.3;
            glColor4f(1.0, 0.5 * ratio, 0.0, alpha);
            glBegin(GL_POLYGON);
            for (int j = 0; j < 360; j++) {
                float angle = j * PI / 180.0;
                glVertex2f(x + cos(angle) * radius,
                           y + sin(angle) * radius);
            }
            glEnd();
        }
    }
};

struct Ray {
    float x, y;
    float r, phi, dr, dphi;
    bool alive;
    std::vector<float> trailX;
    std::vector<float> trailY;

    void draw() {
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i < (int)trailX.size(); i++) {
            float alpha = (float)i / trailX.size();
            glColor4f(1.0, 1.0, 1.0, alpha);
            glVertex2f(trailX[i], trailY[i]);
        }
        glEnd();
    }
};

BlackHole bh;
std::vector<Ray> rays;

void geodesic(float r, float dr, float dphi, float rs,
              float& ddr, float& ddphi) {
    ddphi = -2.0 / r * dr * dphi;
    ddr = r * dphi * dphi - (C * C * rs) / (2.0 * r * r);
}

void rk4step(Ray& ray, float rs, float dt) {
    float r = ray.r, dr = ray.dr;
    float phi = ray.phi, dphi = ray.dphi;
    float ddr, ddphi;

    geodesic(r, dr, dphi, rs, ddr, ddphi);
    float k1r = dr, k1dr = ddr, k1phi = dphi, k1dphi = ddphi;

    geodesic(r+k1r*dt/2, dr+k1dr*dt/2, dphi+k1dphi*dt/2, rs, ddr, ddphi);
    float k2r = dr+k1dr*dt/2, k2dr = ddr, k2phi = dphi+k1dphi*dt/2, k2dphi = ddphi;

    geodesic(r+k2r*dt/2, dr+k2dr*dt/2, dphi+k2dphi*dt/2, rs, ddr, ddphi);
    float k3r = dr+k2dr*dt/2, k3dr = ddr, k3phi = dphi+k2dphi*dt/2, k3dphi = ddphi;

    geodesic(r+k3r*dt, dr+k3dr*dt, dphi+k3dphi*dt, rs, ddr, ddphi);
    float k4r = dr+k3dr*dt, k4dr = ddr, k4phi = dphi+k3dphi*dt, k4dphi = ddphi;

    ray.r    += dt/6.0 * (k1r    + 2*k2r    + 2*k3r    + k4r);
    ray.dr   += dt/6.0 * (k1dr   + 2*k2dr   + 2*k3dr   + k4dr);
    ray.phi  += dt/6.0 * (k1phi  + 2*k2phi  + 2*k3phi  + k4phi);
    ray.dphi += dt/6.0 * (k1dphi + 2*k2dphi + 2*k3dphi + k4dphi);

    ray.x = bh.x + ray.r * cos(ray.phi);
    ray.y = bh.y + ray.r * sin(ray.phi);

    ray.trailX.push_back(ray.x);
    ray.trailY.push_back(ray.y);

    if (ray.trailX.size() > 5000) {
        ray.trailX.erase(ray.trailX.begin());
        ray.trailY.erase(ray.trailY.begin());
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    for (int i = 0; i < (int)rays.size(); i++) {
        if (!rays[i].alive) {
            rays[i].draw();
            continue;
        }

        // Solo muere si entra al agujero negro
        if (rays[i].r < bh.rs) {
            rays[i].alive = false;
            continue;
        }

        rk4step(rays[i], bh.rs, 0.0003); // mas lento
        rays[i].draw();
    }

    bh.draw();
    glFlush();
    glutPostRedisplay();
}

Ray createRay(float startY) {
    Ray r;
    r.x = -1.2;
    r.y = startY;
    r.alive = true;

    float dx = r.x - bh.x;
    float dy = r.y - bh.y;
    r.r   = hypot(dx, dy);
    r.phi = atan2(dy, dx);
    r.dr   = cos(r.phi);
    r.dphi = -sin(r.phi) / r.r;

    r.trailX.push_back(r.x);
    r.trailY.push_back(r.y);
    return r;
}

void mouse(int button, int state, int mx, int my) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float x = (mx / 400.0f) - 1.0f;
        float y = 1.0f - (my / 300.0f);

        // Vector hacia el agujero negro
        float dx = bh.x - x;
        float dy = bh.y - y;
        float dist = hypot(dx, dy);

        // Direccion hacia el agujero negro (misma para todos)
        float vx = dx / dist;
        float vy = dy / dist;

        // Vector perpendicular para dispersar el haz
        float px = -dy / dist;
        float py =  dx / dist;

        for (int i = 0; i < 20; i++) {
            float offset = (i * 0.05f) - 0.5f;

            Ray r;
            r.x = x + px * offset;
            r.y = y + py * offset;
            r.alive = true;

            float rdx = r.x - bh.x;
            float rdy = r.y - bh.y;
            r.r   = hypot(rdx, rdy);
            r.phi = atan2(rdy, rdx);

            // Velocidad paralela para todos
            r.dr   = vx * cos(r.phi) + vy * sin(r.phi);
            r.dphi = (-vx * sin(r.phi) + vy * cos(r.phi)) / r.r;

            r.trailX.push_back(r.x);
            r.trailY.push_back(r.y);
            rays.push_back(r);
        }
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Agujero Negro 2D");
    glClearColor(0.05, 0.05, 0.05, 1.0);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    bh.x = 0.0;
    bh.y = 0.0;
    bh.mass = 1000.0;
    bh.rs = 0.15;

    glutDisplayFunc(display);
    glutMouseFunc(mouse);
    glutMainLoop();
    return 0;
}