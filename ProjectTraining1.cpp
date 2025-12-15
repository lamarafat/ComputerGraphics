// dancing_cat_3d.cpp
// Compile with: g++ dancing_cat_3d.cpp -lGL -lGLU -lglut -o dancing_cat_3d

#include <GL/glut.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>

bool isDancing = false;
float timeAccumulator = 0.0f;
bool partyOver = false;

// متغيرات التحكم بالكاميرا
float cameraAngleX = 30.0f;
float cameraAngleY = 45.0f;
float cameraDistance = 20.0f;
int lastMouseX = 0;
int lastMouseY = 0;
bool mouseDown = false;
bool isDragging = false; // للتمييز بين الكليك والسحب

// ألوان البسس 
const float CAT_COLORS[10][3] = {
    {1.0f, 0.4f, 0.4f},   // أحمر
    {0.4f, 0.4f, 1.0f},   // أزرق
    {1.0f, 0.8f, 0.2f},   // أصفر
    {0.4f, 1.0f, 0.4f},   // أخضر
    {1.0f, 0.4f, 1.0f},   // زهري
    {0.4f, 1.0f, 1.0f},   // سماوي
    {1.0f, 0.6f, 0.2f},   // برتقالي
    {0.8f, 0.4f, 1.0f},   // بنفسجي
    {1.0f, 1.0f, 0.4f},   // أصفر فاتح
    {0.6f, 0.3f, 0.1f}    // بني
};

// إضاءة الديسكو
float discoLights[3][3] = {
    {1.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 1.0f}
};
int currentLight = 0;

struct Cat {
    float x, z;
    float bobOffset;
    float danceAngle;
    float armSwingAngle;
    float armUpDown;
    float legSwing;
    float phase;
    int colorIndex;
    bool isTall;
    bool isSeated;
    float targetX, targetZ;
    float seatRotation;
};

Cat cats[11]; // 10 بسس عادية + بسة طويلة

void drawCube(float size) {
    glutSolidCube(size);
}

void drawSphere(float radius) {
    glutSolidSphere(radius, 20, 20);
}

void drawCone(float base, float height) {
    glutSolidCone(base, height, 15, 15);
}

void drawTorus(float innerRadius, float outerRadius) {
    glutSolidTorus(innerRadius, outerRadius, 20, 20);
}

// رسم الذراع
void drawArm(float swingAngle, float upDownAngle, float scale) {
    glPushMatrix();
    glRotatef(swingAngle, 1, 0, 0);
    glRotatef(upDownAngle, 0, 0, 1);
    glScalef(0.2f * scale, 0.7f * scale, 0.2f * scale);
    drawCube(1.0f);
    glPopMatrix();
}

void drawLeg(float swingAngle, float scale) {
    glPushMatrix();
    glRotatef(swingAngle, 1, 0, 0);
    glScalef(0.25f * scale, 0.8f * scale, 0.25f * scale);
    drawCube(1.0f);
    glPopMatrix();
}

void drawSingleCat(Cat& cat, const float* color, int catId) {
    glPushMatrix();

    float scale = cat.isTall ? 2.0f : 1.0f;
    float heightOffset = cat.isSeated ? 0.4f : (cat.isTall ? 1.5f : 0.8f);

    // تحريك البسة نحو مكان الجلوس
    if (cat.isSeated) {
        float lerpFactor = 0.05f;
        cat.x += (cat.targetX - cat.x) * lerpFactor;
        cat.z += (cat.targetZ - cat.z) * lerpFactor;
    }

    glTranslatef(cat.x, heightOffset + cat.bobOffset, cat.z);

    if (cat.isSeated) {
        glRotatef(cat.seatRotation, 0, 1, 0);
    }
    else {
        glRotatef(cat.danceAngle, 0, 1, 0);
    }

    // رسم اسم البسة للكليك
    glLoadName(catId);

    // الجسم
    glPushMatrix();
    glColor3fv(color);
    glScalef(0.9f * scale, 1.0f * scale, 0.7f * scale);
    drawCube(1.0f);
    glPopMatrix();

    // الرأس
    glPushMatrix();
    glColor3fv(color);
    glTranslatef(0, 0.9f * scale, 0);
    drawSphere(0.55f * scale);
    glPopMatrix();

    // آذان
    glPushMatrix();
    glColor3f(color[0] * 0.8f, color[1] * 0.8f, color[2] * 0.8f);
    glTranslatef(-0.35f * scale, 1.35f * scale, 0);
    glRotatef(-90, 1, 0, 0);
    drawCone(0.25f * scale, 0.5f * scale);
    glTranslatef(0.7f * scale, 0, 0);
    drawCone(0.25f * scale, 0.5f * scale);
    glPopMatrix();

    // عيون
    glPushMatrix();
    glColor3f(1, 1, 1);
    glTranslatef(-0.25f * scale, 0.95f * scale, 0.45f * scale);
    drawSphere(0.15f * scale);
    glTranslatef(0.5f * scale, 0, 0);
    drawSphere(0.15f * scale);
    glPopMatrix();

    // حدقة العين
    glPushMatrix();
    glColor3f(0, 0, 0);
    glTranslatef(-0.25f * scale, 0.95f * scale, 0.58f * scale);
    drawSphere(0.08f * scale);
    glTranslatef(0.5f * scale, 0, 0);
    drawSphere(0.08f * scale);
    glPopMatrix();

    // أنف
    glPushMatrix();
    glColor3f(1, 0.2f, 0.5f);
    glTranslatef(0, 0.8f * scale, 0.55f * scale);
    drawSphere(0.1f * scale);
    glPopMatrix();

    // فم
    glPushMatrix();
    glColor3f(0, 0, 0);
    glTranslatef(0, 0.7f * scale, 0.5f * scale);
    glScalef(0.3f * scale, 0.08f * scale, 0.05f * scale);
    drawCube(1.0f);
    glPopMatrix();

    float armAngle = cat.isSeated ? -10.0f : cat.armSwingAngle;
    float armUpAngle = cat.isSeated ? 0.0f : cat.armUpDown;

    // الذراع اليسرى
    glPushMatrix();
    glTranslatef(-0.6f * scale, 0.2f * scale, 0);
    drawArm(armAngle, armUpAngle, scale);
    glColor3fv(color);
    glPopMatrix();

    // الذراع اليمنى
    glPushMatrix();
    glTranslatef(0.6f * scale, 0.2f * scale, 0);
    drawArm(-armAngle, -armUpAngle, scale);
    glColor3fv(color);
    glPopMatrix();

    float legAngle = cat.isSeated ? 90.0f : cat.legSwing;

    // الرجل اليسرى
    glPushMatrix();
    glTranslatef(-0.25f * scale, -0.7f * scale, 0);
    glColor3fv(color);
    drawLeg(legAngle, scale);
    glPopMatrix();

    // الرجل اليمنى
    glPushMatrix();
    glTranslatef(0.25f * scale, -0.7f * scale, 0);
    glColor3fv(color);
    drawLeg(-legAngle, scale);
    glPopMatrix();

    // ذيل
    glPushMatrix();
    glColor3f(color[0] * 0.9f, color[1] * 0.9f, color[2] * 0.9f);
    glTranslatef(0, 0.4f * scale, -0.7f * scale);
    glRotatef(100 + sin(timeAccumulator * 5.0f + cat.phase) * 25.0f, 1, 0, 0);
    glScalef(0.15f * scale, 0.15f * scale, 1.2f * scale);
    drawCube(1.0f);
    glPopMatrix();

    glPopMatrix();
}

// طاولة مع كيك في الزاوية
void drawTable() {
    glPushMatrix();
    glTranslatef(-8.0f, 0, -8.0f);

    glPushMatrix();
    glColor3f(0.6f, 0.4f, 0.2f);
    glTranslatef(0, 2.0f, 0);
    glScalef(2.5f, 0.2f, 2.5f);
    drawCube(1.0f);
    glPopMatrix();

    for (int i = -1; i <= 1; i += 2) {
        for (int j = -1; j <= 1; j += 2) {
            glPushMatrix();
            glColor3f(0.5f, 0.3f, 0.1f);
            glTranslatef(i * 1.0f, 1.0f, j * 1.0f);
            glScalef(0.2f, 2.0f, 0.2f);
            drawCube(1.0f);
            glPopMatrix();
        }
    }

    glPushMatrix();
    glTranslatef(0, 2.3f, 0);
    glColor3f(0.4f, 0.2f, 0.1f);
    glScalef(1.2f, 0.3f, 1.2f);
    drawCube(1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, 2.5f, 0);
    glColor3f(1.0f, 0.95f, 0.9f);
    glScalef(1.25f, 0.08f, 1.25f);
    drawCube(1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, 2.75f, 0);
    glColor3f(1.0f, 0.9f, 0.7f);
    glScalef(0.9f, 0.3f, 0.9f);
    drawCube(1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, 2.95f, 0);
    glColor3f(1.0f, 0.95f, 0.9f);
    glScalef(0.95f, 0.08f, 0.95f);
    drawCube(1.0f);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0, 3.15f, 0);
    glColor3f(1.0f, 0.7f, 0.8f);
    glScalef(0.6f, 0.3f, 0.6f);
    drawCube(1.0f);
    glPopMatrix();

    for (int i = -1; i <= 1; i++) {
        glPushMatrix();
        glTranslatef(i * 0.2f, 3.4f, 0);
        glColor3f(0.2f, 0.5f, 1.0f);
        glScalef(0.08f, 0.4f, 0.08f);
        drawCube(1.0f);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(i * 0.2f, 3.7f + sin(timeAccumulator * 10.0f + i) * 0.05f, 0);
        glColor3f(1.0f, 0.5f + sin(timeAccumulator * 15.0f) * 0.2f, 0.0f);
        drawSphere(0.1f);
        glColor4f(1.0f, 1.0f, 0.0f, 0.3f);
        drawSphere(0.15f);
        glPopMatrix();
    }

    glPopMatrix();
}

void drawDiscoFloor() {
    glPushMatrix();
    for (int i = -5; i < 5; i++) {
        for (int j = -5; j < 5; j++) {
            glPushMatrix();
            float brightness = 0.3f + 0.3f * sin(timeAccumulator * 2.0f + i + j);
            glColor3f(
                discoLights[currentLight][0] * brightness,
                discoLights[currentLight][1] * brightness,
                discoLights[currentLight][2] * brightness
            );
            glTranslatef(i * 2.0f, -0.05f, j * 2.0f);
            glScalef(1.9f, 0.1f, 1.9f);
            drawCube(1.0f);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void drawDiscoLights() {
    float lightPositions[6][2] = {
        {-6.0f, -6.0f}, {6.0f, -6.0f},
        {-6.0f, 6.0f}, {6.0f, 6.0f},
        {0.0f, -6.0f}, {0.0f, 6.0f}
    };

    for (int i = 0; i < 6; i++) {
        glPushMatrix();
        glTranslatef(lightPositions[i][0], 12.0f, lightPositions[i][1]);
        glColor3f(0.2f, 0.2f, 0.2f);
        glScalef(0.3f, 0.3f, 0.3f);
        drawCube(1.0f);
        glPopMatrix();

        glPushMatrix();
        glTranslatef(lightPositions[i][0], 11.5f, lightPositions[i][1]);
        int colorIndex = (i + (int)(timeAccumulator * 2)) % 3;
        glColor3fv(discoLights[colorIndex]);
        drawSphere(0.4f);
        glPopMatrix();

        glPushMatrix();
        float beamAngle = sin(timeAccumulator * 3.0f + i * 1.0f) * 15.0f;
        glTranslatef(lightPositions[i][0], 10.0f, lightPositions[i][1]);
        glRotatef(-90 + beamAngle, 1, 0, 0);
        glRotatef(sin(timeAccumulator * 2.0f + i) * 20.0f, 0, 1, 0);
        glColor4f(discoLights[colorIndex][0],
            discoLights[colorIndex][1],
            discoLights[colorIndex][2], 0.2f);
        drawCone(1.5f, 8.0f);
        glColor4f(discoLights[colorIndex][0],
            discoLights[colorIndex][1],
            discoLights[colorIndex][2], 0.4f);
        drawCone(0.8f, 8.0f);
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(0, 11.5, 0);
    glRotatef(timeAccumulator * 20.0f, 0, 1, 0);
    glColor3f(0.8f, 0.8f, 0.9f);
    drawSphere(0.6f);
    for (int i = 0; i < 8; i++) {
        float angle = i * 45.0f;
        glPushMatrix();
        glRotatef(angle, 0, 1, 0);
        glTranslatef(0, 0, 0.6f);
        int colorIndex = (i + (int)(timeAccumulator * 3)) % 3;
        glColor3fv(discoLights[colorIndex]);
        drawSphere(0.15f);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawPartyOverMessage() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // خلفية شبه شفافة
    glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f(glutGet(GLUT_WINDOW_WIDTH), 0);
    glVertex2f(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
    glVertex2f(0, glutGet(GLUT_WINDOW_HEIGHT));
    glEnd();

    // صندوق الرسالة
    int boxWidth = 400;
    int boxHeight = 200;
    int centerX = glutGet(GLUT_WINDOW_WIDTH) / 2;
    int centerY = glutGet(GLUT_WINDOW_HEIGHT) / 2;

    glColor4f(0.2f, 0.1f, 0.3f, 0.95f);
    glBegin(GL_QUADS);
    glVertex2f(centerX - boxWidth / 2, centerY - boxHeight / 2);
    glVertex2f(centerX + boxWidth / 2, centerY - boxHeight / 2);
    glVertex2f(centerX + boxWidth / 2, centerY + boxHeight / 2);
    glVertex2f(centerX - boxWidth / 2, centerY + boxHeight / 2);
    glEnd();

    // حدود الصندوق
    glColor3f(1.0f, 0.5f, 0.8f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(centerX - boxWidth / 2, centerY - boxHeight / 2);
    glVertex2f(centerX + boxWidth / 2, centerY - boxHeight / 2);
    glVertex2f(centerX + boxWidth / 2, centerY + boxHeight / 2);
    glVertex2f(centerX - boxWidth / 2, centerY + boxHeight / 2);
    glEnd();

    // النص
    glColor3f(1.0f, 1.0f, 1.0f);
    const char* message = "Party is Over!";
    const char* instruction = "Press ESC to exit";

    glRasterPos2f(centerX - 80, centerY + 20);
    for (const char* c = message; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *c);
    }

    glRasterPos2f(centerX - 70, centerY - 20);
    for (const char* c = instruction; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    float camX = cameraDistance * sin(cameraAngleY * 3.14159f / 180.0f) * cos(cameraAngleX * 3.14159f / 180.0f);
    float camY = cameraDistance * sin(cameraAngleX * 3.14159f / 180.0f);
    float camZ = cameraDistance * cos(cameraAngleY * 3.14159f / 180.0f) * cos(cameraAngleX * 3.14159f / 180.0f);

    gluLookAt(camX, camY, camZ, 0, 2, 0, 0, 1, 0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    drawDiscoFloor();
    drawDiscoLights();
    drawTable();

    glInitNames();
    glPushName(0);

    for (int i = 0; i < 11; i++) {
        drawSingleCat(cats[i], CAT_COLORS[cats[i].colorIndex], i);
    }

    glDisable(GL_BLEND);

    if (partyOver) {
        drawPartyOverMessage();
    }

    glutSwapBuffers();
}

void update(int value) {
    const float dt = 0.016f;

    if (isDancing && !partyOver) {
        timeAccumulator += dt;

        if ((int)(timeAccumulator * 2) % 2 == 0) {
            currentLight = ((int)timeAccumulator) % 3;
        }

        for (int i = 0; i < 11; i++) {
            if (!cats[i].isSeated) {
                cats[i].bobOffset = 0.2f * sin(timeAccumulator * 8.0f + cats[i].phase);
                cats[i].danceAngle = 25.0f * sin(timeAccumulator * 3.5f + cats[i].phase);
                cats[i].armSwingAngle = 35.0f * sin(timeAccumulator * 7.0f + cats[i].phase);
                cats[i].armUpDown = 45.0f * sin(timeAccumulator * 5.0f + cats[i].phase);
                cats[i].legSwing = 30.0f * sin(timeAccumulator * 7.0f + cats[i].phase);
            }
        }
    }
    else {
        for (int i = 0; i < 11; i++) {
            if (!cats[i].isSeated) {
                cats[i].bobOffset *= 0.92f;
                cats[i].danceAngle *= 0.92f;
                cats[i].armSwingAngle *= 0.92f;
                cats[i].armUpDown *= 0.92f;
                cats[i].legSwing *= 0.92f;
            }
        }
    }

    // فحص إذا كل البسس جالسة
    int seatedCount = 0;
    for (int i = 0; i < 11; i++) {
        if (cats[i].isSeated) seatedCount++;
    }
    if (seatedCount == 11 && !partyOver) {
        partyOver = true;
        isDancing = false;
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

void processPick(int x, int y) {
    if (partyOver) return;

    GLuint selectBuf[512];
    GLint viewport[4];

    glGetIntegerv(GL_VIEWPORT, viewport);
    glSelectBuffer(512, selectBuf);
    glRenderMode(GL_SELECT);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluPickMatrix(x, viewport[3] - y, 5.0, 5.0, viewport);
    gluPerspective(60, (float)viewport[2] / viewport[3], 1, 100);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float camX = cameraDistance * sin(cameraAngleY * 3.14159f / 180.0f) * cos(cameraAngleX * 3.14159f / 180.0f);
    float camY = cameraDistance * sin(cameraAngleX * 3.14159f / 180.0f);
    float camZ = cameraDistance * cos(cameraAngleY * 3.14159f / 180.0f) * cos(cameraAngleX * 3.14159f / 180.0f);
    gluLookAt(camX, camY, camZ, 0, 2, 0, 0, 1, 0);

    glInitNames();
    glPushName(0);

    for (int i = 0; i < 11; i++) {
        drawSingleCat(cats[i], CAT_COLORS[cats[i].colorIndex], i);
    }

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    GLint hits = glRenderMode(GL_RENDER);

    if (hits > 0) {
        GLuint minZ = selectBuf[1];
        int selectedCat = selectBuf[3];

        for (int i = 1; i < hits; i++) {
            if (selectBuf[i * 4 + 1] < minZ) {
                minZ = selectBuf[i * 4 + 1];
                selectedCat = selectBuf[i * 4 + 3];
            }
        }

        if (selectedCat >= 0 && selectedCat < 11 && !cats[selectedCat].isSeated) {
            cats[selectedCat].isSeated = true;

            // تحديد موقع الجلوس
            float seatPositions[][2] = {
                {-9.0f, -4.0f}, {-9.0f, -1.0f}, {-9.0f, 2.0f}, {-9.0f, 5.0f},
                {-4.0f, 9.0f}, {-1.0f, 9.0f}, {2.0f, 9.0f}, {5.0f, 9.0f},
                {9.0f, 5.0f}, {9.0f, 2.0f}, {9.0f, -1.0f}
            };

            float seatRotations[] = {
                90.0f, 90.0f, 90.0f, 90.0f,
                180.0f, 180.0f, 180.0f, 180.0f,
                -90.0f, -90.0f, -90.0f
            };

            cats[selectedCat].targetX = seatPositions[selectedCat][0];
            cats[selectedCat].targetZ = seatPositions[selectedCat][1];
            cats[selectedCat].seatRotation = seatRotations[selectedCat];

            std::cout << "Cat " << selectedCat << " is now seated!" << std::endl;
        }
    }
}

void keyboard(unsigned char key, int x, int y) {
    if (key == 'd' || key == 'D') isDancing = true;
    if (key == 'p' || key == 'P') isDancing = false;
    if (key == 27) exit(0);
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            mouseDown = true;
            isDragging = false; // نبدأ بفرض أنه كليك
            lastMouseX = x;
            lastMouseY = y;
        }
        else {
            // عند رفع الزر، إذا ما كان في سحب، نعتبرها كليك
            if (!isDragging) {
                processPick(x, y);
            }
            mouseDown = false;
            isDragging = false;
        }
    }

    if (button == 3) {
        cameraDistance -= 1.0f;
        if (cameraDistance < 5.0f) cameraDistance = 5.0f;
    }
    else if (button == 4) {
        cameraDistance += 1.0f;
        if (cameraDistance > 40.0f) cameraDistance = 40.0f;
    }
}

void mouseMotion(int x, int y) {
    if (mouseDown) {
        float dx = x - lastMouseX;
        float dy = y - lastMouseY;

        // إذا تحركت الماوس، نعتبرها سحب (dragging)
        if (abs(dx) > 1 || abs(dy) > 1) {
            isDragging = true;
        }

        // تحديث زاوية الكاميرا بشكل سلس - بدون شرط المسافة!
        cameraAngleY += dx * 0.3f;  // حساسية أقل شوية عشان يكون سلس
        cameraAngleX += dy * 0.3f;

        // تحديد الحدود للزاوية العمودية
        if (cameraAngleX > 89.0f) cameraAngleX = 89.0f;
        if (cameraAngleX < -89.0f) cameraAngleX = -89.0f;

        lastMouseX = x;
        lastMouseY = y;
        
        glutPostRedisplay(); // تحديث العرض فوراً
    }
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60, (float)w / h, 1, 100);
    glMatrixMode(GL_MODELVIEW);
}

void initCats() {
    srand(time(0));

    //  بسس عادية 
    for (int i = 0; i < 10; i++) {
        float angle = (i * 36.0f) * 3.14159f / 180.0f;
        float radius = 6.0f;
        cats[i].x = radius * cos(angle);
        cats[i].z = radius * sin(angle);
        cats[i].bobOffset = 0;
        cats[i].danceAngle = 0;
        cats[i].armSwingAngle = 0;
        cats[i].armUpDown = 0;
        cats[i].legSwing = 0;
        cats[i].phase = (float)i * 0.6f;
        cats[i].colorIndex = i;
        cats[i].isTall = false;
        cats[i].isSeated = false;
    }

    // البسة الطويلة في النص
    cats[10].x = 0;
    cats[10].z = 0;
    cats[10].bobOffset = 0;
    cats[10].danceAngle = 0;
    cats[10].armSwingAngle = 0;
    cats[10].armUpDown = 0;
    cats[10].legSwing = 0;
    cats[10].phase = 5.0f;
    cats[10].colorIndex = 5; // لون سماوي
    cats[10].isTall = true;
    cats[10].isSeated = false;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
    glutInitWindowSize(1200, 900);
    glutCreateWindow("Disco Cat Party 3D!");

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.05f, 0.15f, 1.0f);

    initCats();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutMotionFunc(mouseMotion);
    glutTimerFunc(16, update, 0);

    glutMainLoop();
    return 0;
