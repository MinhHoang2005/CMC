#include <GL/glut.h>
#include <cmath>
#include <vector>

// ===================================================================
// CÁC CẤU TRÚC DỮ LIỆU (STRUCTS)
// ===================================================================
enum BulletOwner { PLAYER, AI };
enum TankOwner { PLAYER_TANK, AI_TANK };
struct Cloud {
    float x, y, z;
    float scale;
};
struct PineTree {
    float x, y, z;
    bool isStanding;
    float fallAngle;
    float fallAxisX, fallAxisZ; // Trục xoay khi cây đổ
};
struct Bullet {
    float x, y, z;
    float vx, vy, vz;
    bool active;
    BulletOwner owner;
};

struct ExplosionParticle {
    float x, y, z;
    float vx, vy, vz;
    float size;
    float alpha;
    float r, g, b;
};

struct Explosion {
    std::vector<ExplosionParticle> particles;
    bool active;
};

struct Particle { // Khói
    float x, y, z;
    float vy;
    float size;
    float alpha;
};

struct DustParticle { // Bụi
    float x, y, z;
    float vx, vy, vz;
    float size;
    float alpha;
    int zone;
};

struct Star {
    float x, y, z;
    float brightness;
};
std::vector<Star> stars;

// ===================================================================
// DỰ KHAI BÁO HÀM (FORWARD DECLARATIONS)
// ===================================================================
void drawFlag();
void aiFireBullet();
void drawTankBody();
void updateForest();
void drawAdvancedTurret(); // Hàm vẽ tháp pháo nâng cấp
void drawAdvancedBarrel();  // Hàm vẽ nòng pháo nâng cấp
void drawHullDetails();     // Hàm vẽ các chi tiết trên thân xe
void drawCommandersCupola(); // Hàm vẽ chòi chỉ huy


// ===================================================================
// CÁC HẰNG SỐ VÀ BIẾN TOÀN CỤC
// ===================================================================

// ------------------------- Trạng thái Người chơi -------------------------
bool isPlayerTankAlive = true;
long playerDestructionTime = 0;
const int playerRespawnDelay = 3000; // Thời gian hồi sinh: 3000ms = 3 giây
float playerRespawnX, playerRespawnZ, playerRespawnAngle;

// ------------------------- Hằng số Toán học -------------------------
const GLfloat M_PI = 3.14159265f;
const float gravity = 0.000001f;


// ------------------------- Môi trường Bầu trời -------------------------
std::vector<Cloud> clouds;
float cloudDrift = 0.0f;
std::vector<PineTree> forest;
const int NUM_TREES = 1000; // Bạn có thể thay đổi số lượng cây
bool isNight = false;

// ------------------------- Điều khiển Camera -------------------------
float cameraYaw = 0.0f;
float cameraPitch = -20.0f;
float cameraDistance = 10.0f;
bool isMouseLeftDown = false;
int lastMouseX = 0, lastMouseY = 0;

// ------------------------- Xe Tăng Người Chơi -------------------------
GLfloat tankAngle = 0.0f;
GLfloat moveX = 0.5f;
GLfloat moveZ = 0.5f;
float turretYaw = 0.0f;
float barrelPitch = 0.0f;
float wheelRotation = 0.0f;
float trackOffset = 0.0f;
bool areLightsOn = false;

// ------------------------- Xe Tăng AI -------------------------
bool aiTankAlive = true;
float aiTankX = -15.0f;
float aiTankZ = -15.0f;
float aiTankAngle = 90.0f;
int aiState = 0; // 0: đi thẳng, 1: quay phải
float aiStateTimer = 0.0f;
long lastAIFireTime = 0;
const int aiFireInterval = 2000; // 2000 mili-giây = 2 giây
long aiDestructionTime = 0;
const int aiRespawnDelay = 5000; // AI hồi sinh sau 5 giây
const float initialAITankX = -15.0f; // Lưu vị trí ban đầu
const float initialAITankZ = -15.0f;
float aiTurretYaw = 0.0f;
float aiBarrelPitch = 1.5f;

// ------------------------- Xe Tăng Tĩnh (Mục tiêu) -------------------------
bool staticTankAlive = true;
float staticTankX = 10.0f;
float staticTankY = 0.7f;
float staticTankZ = -20.0f;
long staticDestructionTime = 0;
const int staticRespawnDelay = 10000; // Xe tĩnh hồi sinh sau 10 giây

// ------------------------- Đạn và Hiệu ứng -------------------------
std::vector<struct Bullet> bullets;
bool showTrajectory = false;
bool readyToFire = false;

bool isMuzzleFlashActive = false;
int muzzleFlashTimer = 0;
bool isAIMuzzleFlashActive = false;
int aiMuzzleFlashTimer = 0;

bool g_isDrawingActiveTank = false;
bool g_isDrawingAITank = false;

std::vector<struct Explosion> explosions;

const int MAX_PARTICLES = 100;
struct Particle particles[MAX_PARTICLES]; // Khói

const int MAX_DUST_PARTICLES = 400;
struct DustParticle dustParticles[MAX_DUST_PARTICLES]; // Bụi
static int nextPlayerDustIndex = 0;
static int nextAIDustIndex = MAX_DUST_PARTICLES / 2;

float flagWave = 0.0f;

// ------------------------- Trạng thái Bàn phím -------------------------
bool wPressed = false;
bool sPressed = false;
bool aPressed = false;
bool dPressed = false;





// ===================================================================
// CÁC HÀM KHỞI TẠO HIỆU ỨNG
// ===================================================================

void initParticles() { // Khói
    for (int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].x = ((rand() % 100) - 50) / 500.0f;
        particles[i].y = 0.0f;
        particles[i].z = ((rand() % 100) - 50) / 500.0f;
        particles[i].vy = 0.01f + ((rand() % 100) / 10000.0f);
        particles[i].size = 0.1f;
        particles[i].alpha = 1.0f;
    }
}

void initDustParticles() { // Bụi
    for (int i = 0; i < MAX_DUST_PARTICLES; i++) {
        dustParticles[i].alpha = 0.0f;
        dustParticles[i].zone = i % 4;
    }
}


// ===================================================================
// CÁC HÀM VẼ THÀNH PHẦN (DRAWING FUNCTIONS)
// ===================================================================

// ------------------------- Vẽ Môi trường -------------------------
void drawGround() {
    GLfloat groundMatAmbient[] = { 0.2f, 0.5f, 0.2f, 1.0f };
    GLfloat groundMatDiffuse[] = { 0.2f, 0.8f, 0.2f, 1.0f };
    GLfloat noSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f }; // Màu phản chiếu là màu đen (không có)
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, groundMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, groundMatDiffuse);

    glBegin(GL_QUADS);
    glNormal3f(0.0, 1.0, 0.0);
    // THAY ĐỔI CÁC GIÁ TRỊ DƯỚI ĐÂY
    glVertex3f(-500.0, 0.0, -500.0);
    glVertex3f(-500.0, 0.0, 500.0);
    glVertex3f(500.0, 0.0, 500.0);
    glVertex3f(500.0, 0.0, -500.0);
    glEnd();
}

void initStars() {
    for (int i = 0; i < 500; i++) { // Tạo 500 ngôi sao
        Star s;
        // Phân bố ngẫu nhiên trên một nửa quả cầu bầu trời
        s.x = (rand() % 380 - 190);
        s.y = (rand() % 100 + 80); // Giảm độ cao một chút
        s.z = (rand() % 380 - 190);
        s.brightness = (rand() % 100) / 100.0f * 0.5f + 0.5f; // Độ sáng ngẫu nhiên
        stars.push_back(s);
    }
}

// Hàm vẽ các vì sao
void drawStars() {
    glDisable(GL_LIGHTING);
    glPointSize(2.0); // Kích thước các điểm sao
    glBegin(GL_POINTS);
    for (const auto& s : stars) {
        glColor3f(s.brightness, s.brightness, s.brightness);
        glVertex3f(s.x, s.y, s.z);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

void drawPineTree() {

    GLfloat noSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f };

    // Vẽ thân cây
    GLfloat trunkMat[] = { 0.4f, 0.25f, 0.1f, 1.0f }; // Màu nâu
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, trunkMat);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);
    glPushMatrix();
    glScalef(0.5f, 4.0f, 0.5f);
    glutSolidCube(1.0f);
    glPopMatrix();

    // Vẽ tán lá
    GLfloat foliageMat[] = { 0.1f, 0.4f, 0.1f, 1.0f }; // Màu xanh đậm
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, foliageMat);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);
    glPushMatrix();
    glTranslatef(0.0f, 3.0f, 0.0f);
    glRotatef(-90, 1, 0, 0);
    glutSolidCone(2.0, 4.0, 10, 5);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, 1.5f, 0.0f);
    glRotatef(-90, 1, 0, 0);
    glutSolidCone(2.5, 4.0, 10, 5);
    glPopMatrix();
}
void drawForest() {
    for (auto& tree : forest) {
        glPushMatrix();
        glTranslatef(tree.x, tree.y, tree.z);
        if (!tree.isStanding) {
            glRotatef(tree.fallAngle, tree.fallAxisX, 0.0f, tree.fallAxisZ);
        }
        drawPineTree();
        glPopMatrix();
    }
}
void initClouds() {
    for (int i = 0; i < 10; i++) { // Tạo 10 đám mây
        Cloud c;
        c.x = (rand() % 400) - 200; // Phân bố ngẫu nhiên trên một khu vực rộng
        c.y = (rand() % 20) + 40;   // Độ cao ngẫu nhiên từ 40 đến 60
        c.z = (rand() % 400) - 200;
        c.scale = (rand() % 10) / 10.0f + 1.0f; // Kích thước ngẫu nhiên
        clouds.push_back(c);
    }
}
void drawSky() {
    glDisable(GL_LIGHTING); // Tắt ánh sáng để mặt trời và mây tự phát sáng

    if (isNight) {
        // Vẽ Mặt trăng
        glPushMatrix();
        glColor3f(0.9f, 0.9f, 0.9f); // Màu xám trắng
        glTranslatef(200.0f, 80.0f, -200.0f); // Vị trí khác mặt trời
        glutSolidSphere(15.0f, 30, 30); // Nhỏ hơn mặt trời
        glPopMatrix();
        // Vẽ sao
        drawStars();
    }
    else {

        // Vẽ Mặt trời
        glPushMatrix();
        glColor3f(1.0f, 1.0f, 0.0f); // Màu vàng
        glTranslatef(-200.0f, 100.0f, -200.0f); // Đặt ở vị trí xa
        glutSolidSphere(20.0f, 30, 30); // Vẽ hình cầu
        glPopMatrix();
    }
    // Vẽ Mây
    glColor3f(1.0f, 1.0f, 1.0f); // Màu trắng
    for (size_t i = 0; i < clouds.size(); i++) {
        glPushMatrix();
        // Áp dụng vị trí, sự trôi dạt và kích thước của mây
        glTranslatef(clouds[i].x + cloudDrift, clouds[i].y, clouds[i].z);
        glScalef(clouds[i].scale, clouds[i].scale, clouds[i].scale);

        // Một đám mây được tạo từ vài hình cầu chồng lên nhau
        glutSolidSphere(5.0f, 20, 20);
        glTranslatef(5.0f, -2.0f, 1.0f);
        glutSolidSphere(4.0f, 20, 20);
        glTranslatef(-10.0f, 0.0f, -2.0f);
        glutSolidSphere(4.5f, 20, 20);

        glPopMatrix();
    }

    glEnable(GL_LIGHTING); // Bật lại ánh sáng cho các đối tượng khác
}

// ------------------------- Vẽ Hiệu ứng -------------------------
void drawSmoke() {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        glColor4f(0.3f, 0.3f, 0.3f, particles[i].alpha);
        glPushMatrix();
        glTranslatef(particles[i].x, particles[i].y, particles[i].z);
        glutSolidSphere(particles[i].size, 10, 10);
        glPopMatrix();
    }
}

void drawDust(float x, float z, float angle, TankOwner owner) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glPushMatrix();
    glTranslatef(x, 0.7f, z);
    glRotatef(angle, 0.0f, 1.0f, 0.0f);

    // Xác định phạm vi các hạt cần vẽ
    int startIndex = (owner == PLAYER_TANK) ? 0 : (MAX_DUST_PARTICLES / 2);
    int endIndex = (owner == PLAYER_TANK) ? (MAX_DUST_PARTICLES / 2) : MAX_DUST_PARTICLES;

    for (int i = startIndex; i < endIndex; i++) { // Chỉ vẽ các hạt trong phạm vi
        if (dustParticles[i].alpha > 0.0f) {
            glColor4f(0.5f, 0.45f, 0.4f, dustParticles[i].alpha);
            glPushMatrix();
            glTranslatef(dustParticles[i].x, dustParticles[i].y, dustParticles[i].z);
            glutSolidSphere(dustParticles[i].size, 8, 8);
            glPopMatrix();
        }
    }
    glPopMatrix();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawBullets() {
    glDisable(GL_LIGHTING);
    for (auto& b : bullets) {
        if (!b.active) continue;
        glPushMatrix();
        glTranslatef(b.x, b.y, b.z);
        glColor3f(0.0f, 0.0f, 0.0f);
        glutSolidSphere(0.2f, 10, 10);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

void drawExplosions() {
    glDisable(GL_LIGHTING);
    for (auto& e : explosions) {
        if (!e.active) continue;
        for (auto& p : e.particles) {
            glColor4f(p.r, p.g, p.b, p.alpha);
            glPushMatrix();
            glTranslatef(p.x, p.y, p.z);
            glutSolidSphere(p.size, 10, 10);
            glPopMatrix();
        }
    }
    glEnable(GL_LIGHTING);
}

void drawTrajectory() {
    // --- Tính toán vị trí chính xác ---
    float distance = 3.0f; // Khoảng cách từ tâm xe ra đầu nòng
    float finalAngleRad = (tankAngle + turretYaw) * M_PI / 180.0f;

    float x = moveX + distance * sin(finalAngleRad);
    float y = 2.75f; // Độ cao giữ nguyên
    float z = moveZ + distance * cos(finalAngleRad);

    float speed = 0.2f;
    float vx = speed * sin((tankAngle + turretYaw) * M_PI / 180.0f) * cos(barrelPitch * M_PI / 180.0f);
    float vy = speed * sin(barrelPitch * M_PI / 180.0f);
    float vz = speed * cos((tankAngle + turretYaw) * M_PI / 180.0f) * cos(barrelPitch * M_PI / 180.0f);

    glColor3f(0.0f, 0.0f, 0.0f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i < 300; i++) {
        glVertex3f(x, y, z);
        x += vx;
        y += vy;
        z += vz;
        vy -= gravity;
        if (y < 0.0f) break;
    }
    glEnd();
    glLineWidth(1.0f);
}

void drawMuzzleFlash() {
    if (g_isDrawingActiveTank) {
        // Chỉ vẽ nếu là xe người chơi VÀ hiệu ứng người chơi đang bật
        if (!isMuzzleFlashActive) return;
    }
    else if (g_isDrawingAITank) {
        // Chỉ vẽ nếu là xe AI VÀ hiệu ứng AI đang bật
        if (!isAIMuzzleFlashActive) return;
    }
    else {
        // Nếu là xe tĩnh hoặc bất kỳ vật thể nào khác, không bao giờ vẽ
        return;
    }


    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 0.7f, 0.2f);

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 4.0f + 0.3f);
    glutSolidSphere(0.6f, 16, 16);
    glPopMatrix();

    glEnable(GL_LIGHTING);
}

// ------------------------- Vẽ Xe Tăng và các bộ phận -------------------------
void drawExhaustPipe() {
    float pipeRadius = 0.15f;
    float pipeHeight = 1.0f;

    GLfloat pipeMatAmbient[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    GLfloat pipeMatDiffuse[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, pipeMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, pipeMatDiffuse);

    GLUquadric* quad = gluNewQuadric();

    glPushMatrix();
    glTranslatef(1.0f, 1.5f, -2.0f);
    glRotatef(-90, 1, 0, 0);

    gluCylinder(quad, pipeRadius, pipeRadius, pipeHeight, 20, 1);
    glTranslatef(0.0f, 0.0f, pipeHeight);
    gluDisk(quad, 0.0f, pipeRadius, 20, 1);

    glPopMatrix();
    gluDeleteQuadric(quad);
}

void drawBarrel() {
    float baseRadius = 0.25f;
    float baseLength = 0.3f;
    float barrelRadius = 0.18f;
    float barrelLength = 4.0f;

    GLfloat barrelMatAmbient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat barrelMatDiffuse[] = { 0.4f, 0.4f, 0.4f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, barrelMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, barrelMatDiffuse);

    GLUquadric* quad = gluNewQuadric();

    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 1.5f);
    // Quyết định góc nâng/hạ nòng dựa trên loại xe đang vẽ
    float currentBarrelPitch = 0.0f;
    if (g_isDrawingActiveTank) {
        currentBarrelPitch = barrelPitch; // Dùng biến của người chơi
    }
    else if (g_isDrawingAITank) {
        currentBarrelPitch = aiBarrelPitch; // Dùng biến của AI
    }
    // Nếu là xe tĩnh, currentBarrelPitch sẽ giữ nguyên giá trị 0.0

    glRotatef(-currentBarrelPitch, 1.0f, 0.0f, 0.0f); // Sử dụng góc chính xác

    gluCylinder(quad, baseRadius, baseRadius, baseLength, 20, 1);
    glTranslatef(0.0f, 0.0f, baseLength);
    gluCylinder(quad, barrelRadius, barrelRadius, barrelLength, 20, 1);

    drawMuzzleFlash();

    glPopMatrix();
    gluDeleteQuadric(quad);
}

void drawFlag() {
    glPushMatrix();
    glTranslatef(-0.5f, 1.3f, -0.5f);
    glRotatef(90, 1, 0, 0);

    // Cột cờ
    GLfloat poleMatAmbient[] = { 0.4f, 0.4f, 0.4f, 1.0f };
    GLfloat poleMatDiffuse[] = { 0.6f, 0.6f, 0.6f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, poleMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, poleMatDiffuse);

    float poleRadius = 0.03f;
    float poleHeight = 1.5f;

    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(poleRadius, poleHeight, poleRadius); glVertex3f(-poleRadius, poleHeight, poleRadius); glVertex3f(-poleRadius, 0.0f, poleRadius); glVertex3f(poleRadius, 0.0f, poleRadius);
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(poleRadius, 0.0f, -poleRadius); glVertex3f(-poleRadius, 0.0f, -poleRadius); glVertex3f(-poleRadius, poleHeight, -poleRadius); glVertex3f(poleRadius, poleHeight, -poleRadius);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(poleRadius, poleHeight, -poleRadius); glVertex3f(poleRadius, poleHeight, poleRadius); glVertex3f(poleRadius, 0.0f, poleRadius); glVertex3f(poleRadius, 0.0f, -poleRadius);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-poleRadius, 0.0f, -poleRadius); glVertex3f(-poleRadius, 0.0f, poleRadius); glVertex3f(-poleRadius, poleHeight, poleRadius); glVertex3f(-poleRadius, poleHeight, -poleRadius);
    glEnd();

    // Lá cờ
    glTranslatef(0.0f, poleHeight, 0.0f);
    glRotatef(90, 0, 1, 0);

    GLfloat flagMatAmbient[] = { 0.8f, 0.0f, 0.0f, 1.0f };
    GLfloat flagMatDiffuse[] = { 1.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, flagMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, flagMatDiffuse);

    float flagWidth = 1.2f;
    float flagHeight = 0.8f;
    int segments = 20;

    glBegin(GL_QUADS);
    for (int i = 0; i < segments; i++) {
        float x1 = (float)i / segments * flagWidth;
        float x2 = (float)(i + 1) / segments * flagWidth;
        float y1 = sin(x1 * 4.0f + flagWave) * 0.1f;
        float y2 = sin(x2 * 4.0f + flagWave) * 0.1f;
        glNormal3f(0, 0, 1);
        glVertex3f(x1, y1 + flagHeight / 2, 0);
        glVertex3f(x2, y2 + flagHeight / 2, 0);
        glVertex3f(x2, y2 - flagHeight / 2, 0);
        glVertex3f(x1, y1 - flagHeight / 2, 0);
    }
    glEnd();

    // Ngôi sao
    glDisable(GL_LIGHTING);

    glColor3f(1.0f, 1.0f, 0.0f);


    auto drawStar = [&]() {
        const float r_outer = 0.2f;
        const float r_inner = 0.08f;
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, 0, 0);
        for (int i = 0; i <= 10; ++i) {
            float angle = i * M_PI / 5.0f;
            float r = (i % 2 == 0) ? r_outer : r_inner;
            glVertex3f(r * cos(angle - M_PI / 2.0f), r * sin(angle - M_PI / 2.0f), 0);
        }
        glEnd();
        };

    glPushMatrix();
    glTranslatef(flagWidth / 2, sin(flagWidth / 2 * 4.0f + flagWave) * 0.1f, 0.01f);
    glRotatef(180, 1, 0, 0);
    drawStar();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(flagWidth / 2, sin(flagWidth / 2 * 4.0f + flagWave) * 0.1f, -0.01f);
    glRotatef(180, 1, 0, 0);
    drawStar();
    glPopMatrix();

    glEnable(GL_LIGHTING);
    glPopMatrix();
}

void drawTurret(float r, float R, float h, float scaleZ) {
    int sides = 6;
    float angleStep = 2 * M_PI / sides;

    // --- Lambda drawHexPrism đã được thêm Normals ---
    auto drawHexPrism = [&](float radiusBottom, float radiusTop, float height) {
        // Vẽ các mặt bên
        glBegin(GL_QUADS);
        for (int i = 0; i < sides; i++) {
            float angle1 = i * angleStep;
            float angle2 = (i + 1) * angleStep;

            // Tính và đặt vector pháp tuyến cho mặt bên
            float midAngle = (angle1 + angle2) / 2.0f;
            glNormal3f(cos(midAngle), 0.0f, sin(midAngle));

            // Vẽ các đỉnh
            float x1b = radiusBottom * cos(angle1), z1b = radiusBottom * sin(angle1) * scaleZ;
            float x2b = radiusBottom * cos(angle2), z2b = radiusBottom * sin(angle2) * scaleZ;
            float x1t = radiusTop * cos(angle1), z1t = radiusTop * sin(angle1) * scaleZ;
            float x2t = radiusTop * cos(angle2), z2t = radiusTop * sin(angle2) * scaleZ;
            glVertex3f(x1b, 0, z1b); glVertex3f(x2b, 0, z2b); glVertex3f(x2t, height, z2t); glVertex3f(x1t, height, z1t);
        }
        glEnd();

        // Vẽ mặt đáy
        glBegin(GL_POLYGON);
        glNormal3f(0.0f, -1.0f, 0.0f); // Pháp tuyến hướng xuống
        for (int i = 0; i < sides; i++) { float angle = i * angleStep; glVertex3f(radiusBottom * cos(angle), 0, radiusBottom * sin(angle) * scaleZ); }
        glEnd();

        // Vẽ mặt trên
        glBegin(GL_POLYGON);
        glNormal3f(0.0f, 1.0f, 0.0f); // Pháp tuyến hướng lên
        for (int i = 0; i < sides; i++) { float angle = i * angleStep; glVertex3f(radiusTop * cos(angle), height, radiusTop * sin(angle) * scaleZ); }
        glEnd();
        };
    // --- Kết thúc Lambda ---

    // Đặt vật liệu cho tháp pháo chính
    GLfloat turretMatAmbient[] = { 0.15f, 0.2f, 0.1f, 1.0f };
    GLfloat turretMatDiffuse[] = { 0.3f, 0.4f, 0.2f, 1.0f };
    GLfloat turretMatSpecular[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    GLfloat turretShininess[] = { 15.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, turretMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, turretMatDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, turretMatSpecular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, turretShininess);

    // Vẽ 2 khối lăng trụ của tháp pháo
    glPushMatrix();
    glTranslatef(0.0f, 1.6f, 0.0f);
    // Quyết định góc xoay tháp pháo dựa trên loại xe đang vẽ
    float currentTurretYaw = 0.0f;
    if (g_isDrawingActiveTank) {
        currentTurretYaw = turretYaw; // Dùng biến của người chơi
    }
    else if (g_isDrawingAITank) {
        currentTurretYaw = aiTurretYaw; // Dùng biến của AI
    }
    // Nếu là xe tĩnh, currentTurretYaw sẽ giữ nguyên giá trị 0.0

    glRotatef(currentTurretYaw, 0.0f, 1.0f, 0.0f); // Sử dụng góc xoay chính xác
    drawHexPrism(r, R, h);
    glTranslatef(0.0f, h, 0.0f);
    drawHexPrism(R, r, h);
    drawBarrel();
    glPopMatrix();

    // Vẽ chòi chỉ huy
    glPushMatrix();
    glTranslatef(0.0f, h * 2.0f + 1.2f, 0.0f);
    glRotatef(-90, 1, 0, 0);

    GLfloat capMatAmbient[] = { 0.05f, 0.05f, 0.05f, 1.0f };
    GLfloat capMatDiffuse[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, capMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, capMatDiffuse);

    GLUquadric* cap = gluNewQuadric();
    float capRadius = r * 0.6f;
    float capHeight = 0.5f;
    gluCylinder(cap, capRadius, capRadius, capHeight, 30, 1);
    glTranslatef(0.0f, 0.0f, capHeight);
    gluDisk(cap, 0.0f, capRadius, 30, 1);
    gluDeleteQuadric(cap);

    drawFlag();
    glPopMatrix();
}

void drawTurretBase() {
    float radius = 0.6f;
    float height = 0.2f;

    GLfloat turretMatAmbient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    GLfloat turretMatDiffuse[] = { 0.4f, 0.4f, 0.4f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, turretMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, turretMatDiffuse);

    GLUquadric* quad = gluNewQuadric();
    glPushMatrix();
    glTranslatef(0.0f, 1.0f + 0.5f, 0.0f);
    glRotatef(-90, 1, 0, 0);
    gluDisk(quad, 0.0f, radius, 30, 1);
    gluCylinder(quad, radius, radius, height, 30, 1);
    glTranslatef(0, 0, height);
    gluDisk(quad, 0.0f, radius, 30, 1);
    glPopMatrix();
    gluDeleteQuadric(quad);
}

void drawTracks(float bottomWidth, float bottomLength) {
    float bigWheelRadius = 0.5f;
    float smallWheelRadius = bigWheelRadius / 2.0f;
    float wheelThickness = bottomWidth / 4.0f;

    float bigWheelY = 0.5f - bigWheelRadius;
    float smallWheelY = 0.5f - smallWheelRadius;
    float sideOffset = (bottomWidth / 2.0f) + (wheelThickness / 2.0f);


    GLfloat trackMatAmbient[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    GLfloat trackMatDiffuse[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, trackMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, trackMatDiffuse);

    // THAY ĐỔI 1: Thêm tham số 'side' vào hàm drawWheel
    auto drawWheel = [&](float radius, float side) {
        // Vẽ thân bánh xe (giữ nguyên)
        GLUquadric* quad = gluNewQuadric();
        gluDisk(quad, 0.0f, radius, 20, 1);
        gluCylinder(quad, radius, radius, wheelThickness, 20, 1);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, wheelThickness);
        gluDisk(quad, 0.0f, radius, 20, 1);
        glPopMatrix();
        gluDeleteQuadric(quad);

        // Vẽ vạch kẻ
        glDisable(GL_LIGHTING);
        glColor3f(0.1f, 0.1f, 0.1f);
        glLineWidth(3.0f);

        // THAY ĐỔI 2: Quyết định vị trí vạch kẻ dựa trên 'side'
        float lineZ_offset;
        // Giả sử side > 0 là bên phải, side < 0 là bên trái
        // Do hệ tọa độ đối xứng, "mặt ngoài" của bên trái lại nằm ở Z = 0
        if (side > 0) {
            lineZ_offset = wheelThickness + 0.001f; // Mặt ngoài của bánh bên phải
        }
        else {
            lineZ_offset = 0.001f; // "Mặt ngoài" của bánh bên trái
        }

        glBegin(GL_LINES);
        glVertex3f(0.0f, 0.0f, lineZ_offset);
        glVertex3f(0.0f, radius * 0.9f, lineZ_offset);
        glEnd();

        glLineWidth(1.0f);
        glEnable(GL_LIGHTING);
        };

    auto drawSide = [&](float side) {
        glPushMatrix();
        glTranslatef(side * sideOffset, -0.2f, 0.0f);
        float spacing = (bottomLength - 2.0f * smallWheelRadius * 2.0f) / 4.0f;

        // Vẽ 5 bánh lớn
        for (int i = 0; i < 5; i++) {
            float z = bottomLength / 2.0f - smallWheelRadius * 2.0f - i * spacing;
            glPushMatrix();
            glTranslatef(0.0f, bigWheelY, z);
            glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
            glRotatef(wheelRotation, 0.0f, 0.0f, 1.0f);
            drawWheel(bigWheelRadius, side); // THAY ĐỔI 3: Truyền 'side' vào
            glPopMatrix();
        }

        // Vẽ 2 bánh nhỏ
        float smallZFront = bottomLength / 1.8f;
        float smallZBack = -bottomLength / 1.8f;
        glPushMatrix();
        glTranslatef(0.0f, smallWheelY, smallZFront);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(wheelRotation, 0.0f, 0.0f, 1.0f);
        drawWheel(smallWheelRadius, side); // THAY ĐỔI 3: Truyền 'side' vào
        glPopMatrix();
        glPushMatrix();
        glTranslatef(0.0f, smallWheelY, smallZBack);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(wheelRotation, 0.0f, 0.0f, 0.1f);
        drawWheel(smallWheelRadius, side); // THAY ĐỔI 3: Truyền 'side' vào
        glPopMatrix();
        glPopMatrix();
        };

    // Vẽ hai bên
    drawSide(-1.2f); // Bên trái
    drawSide(0.8f);  // Bên phải
}

void drawWheelCover(float bottomWidth, float bottomLength) {
    float trackWidth = 0.7f;
    float trackProfileHeight = 0.15f;
    float rearSlopeOffset = -0.55f;

    auto drawSide = [&](float side) {
        glPushMatrix();
        float sideOffset = side * (bottomWidth / 2.0f);
        glTranslatef(sideOffset, -0.2f, 0.0f);

        std::vector<std::pair<float, float>> pathPoints;
        float bigWheelRadius = 0.5f, smallWheelRadius = 0.25f;
        float bigWheelY = 0.5f - bigWheelRadius, smallWheelY = 0.5f - smallWheelRadius;
        float spacing = (bottomLength - 2.0f * smallWheelRadius * 2.0f) / 4.0f;
        std::vector<std::pair<float, float>> wheelCenters;
        wheelCenters.push_back({ smallWheelY, bottomLength / 1.8f });
        for (int i = 0; i < 5; i++) { wheelCenters.push_back({ bigWheelY, (bottomLength / 2.0f - smallWheelRadius * 2.0f - i * spacing) }); }
        wheelCenters.push_back({ smallWheelY, -bottomLength / 1.8f });

        int segments = 12;
        for (int i = 0; i <= segments; i++) { float angle = M_PI / 2.0f + M_PI * ((float)i / segments); pathPoints.push_back({ wheelCenters[6].first + (smallWheelRadius + rearSlopeOffset) * sin(angle), wheelCenters[6].second + smallWheelRadius * cos(angle) }); }
        float topHeight = wheelCenters[0].first + smallWheelRadius; float frontZ = wheelCenters[0].second; float rearZ = wheelCenters[6].second; int topSegments = 10;
        for (int i = 0; i <= topSegments; i++) { float z = rearZ + (frontZ - rearZ) * ((float)i / topSegments); pathPoints.push_back({ topHeight, z }); }
        for (int i = 0; i <= segments; i++) { float angle = M_PI / 2.0f - M_PI * ((float)i / segments); pathPoints.push_back({ wheelCenters[0].first + smallWheelRadius * sin(angle), wheelCenters[0].second + smallWheelRadius * cos(angle) }); }
        pathPoints.push_back({ wheelCenters[1].first - bigWheelRadius, wheelCenters[1].second }); pathPoints.push_back({ wheelCenters[5].first - bigWheelRadius, wheelCenters[5].second });
        pathPoints.push_back(pathPoints.front());

        GLfloat beltMat[] = { 0.1f, 0.1f, 0.1f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, beltMat);

        GLfloat noSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f }; // Màu phản chiếu là đen (không bóng)
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);

        for (size_t i = 0; i < pathPoints.size() - 1; ++i) {
            std::pair<float, float> p1 = pathPoints[i]; std::pair<float, float> p2 = pathPoints[i + 1];
            float dx = p2.second - p1.second; float dy = p2.first - p1.first; float length = sqrt(dx * dx + dy * dy); float angle = atan2(dy, dx) * 180.0f / M_PI;
            glPushMatrix();
            glTranslatef(0.0f, (p1.first + p2.first) / 2.0f, (p1.second + p2.second) / 2.0f);
            glRotatef(angle, -1.0f, 0.0f, 0.0f);
            glScalef(trackWidth, trackProfileHeight, length);
            glutSolidCube(1.0f);
            glPopMatrix();

            float totalPathLength = 0;
            for (size_t j = 0; j < pathPoints.size() - 1; ++j) { float p_dy = pathPoints[j + 1].first - pathPoints[j].first; float p_dz = pathPoints[j + 1].second - pathPoints[j].second; totalPathLength += sqrt(p_dy * p_dy + p_dz * p_dz); }

            int numGrousers = 40; float grouserSpacing = totalPathLength / numGrousers; float animatedOffset = fmod(trackOffset, grouserSpacing);
            glDisable(GL_LIGHTING); glColor3f(0.0f, 0.0f, 0.0f);

            for (int k = 0; k < numGrousers; ++k) {
                float currentDist = animatedOffset + k * grouserSpacing;
                float dist_covered = 0;
                for (size_t j = 0; j < pathPoints.size() - 1; ++j) {
                    std::pair<float, float> g_p1 = pathPoints[j]; std::pair<float, float> g_p2 = pathPoints[j + 1];
                    float g_dy = g_p2.first - g_p1.first; float g_dz = g_p2.second - g_p1.second; float segmentLength = sqrt(g_dy * g_dy + g_dz * g_dz);
                    if (segmentLength > 0 && currentDist >= dist_covered && currentDist < dist_covered + segmentLength) {
                        float t = (currentDist - dist_covered) / segmentLength;
                        float y = (1 - t) * g_p1.first + t * g_p2.first; float z = (1 - t) * g_p1.second + t * g_p2.second;
                        float g_angle = atan2(g_dy, g_dz) * 180.0f / M_PI;
                        glPushMatrix();
                        glTranslatef(0.0f, y, z);
                        glRotatef(g_angle, 1.0f, 0.0f, 0.0f);
                        glTranslatef(0.0f, trackProfileHeight / 2.0f + 0.01f, 0.0f);
                        glScalef(trackWidth, 0.05f, 0.2f);
                        glutSolidCube(1.0f);
                        glPopMatrix();
                        break;
                    }
                    dist_covered += segmentLength;
                }
            }
            glEnable(GL_LIGHTING);
        }
        glPopMatrix();
        };

    drawSide(1.25f);
    drawSide(-1.25f);
}

void drawAndSetupHeadlights() {
    // CHỈ THỰC HIỆN KHI VẼ XE CỦA NGƯỜI CHƠI
    if (!g_isDrawingActiveTank) {
        return; // Nếu không phải xe người chơi, không làm gì cả
    }
    float lightX = 1.75f, lightY = 0.675f, lightZ = 3.0f;

    auto drawHeadlightModel = [&](bool isLit) {
        GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        GLfloat noSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f };
        GLfloat housingMat[] = { 0.2f, 0.2f, 0.2f, 1.0f };
        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, housingMat);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);
        glPushMatrix();
        glScalef(0.3f, 0.2f, 0.25f);
        glutSolidCube(1.0f);
        glPopMatrix();

        if (isLit) {
            GLfloat lensEmission[] = { 1.0f, 1.0f, 0.8f, 1.0f };
            glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, lensEmission);
        }
        else {
            GLfloat lensMat[] = { 0.8f, 0.8f, 0.7f, 1.0f };
            glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, lensMat);
            glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);
            glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);
        }
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.24f);
        GLdouble clipPlane[] = { 0.0, 0.0, -1.0, 0.0 };
        glClipPlane(GL_CLIP_PLANE0, clipPlane);
        glEnable(GL_CLIP_PLANE0);
        glutSolidSphere(0.11f, 15, 15);
        glDisable(GL_CLIP_PLANE0);
        glPopMatrix();
        };

    glPushMatrix(); glTranslatef(-lightX, lightY, lightZ); glRotatef(-5.0f, 0.0f, 1.0f, 0.0f); drawHeadlightModel(areLightsOn); glPopMatrix();
    glPushMatrix(); glTranslatef(lightX, lightY, lightZ); glRotatef(5.0f, 0.0f, 1.0f, 0.0f); drawHeadlightModel(areLightsOn); glPopMatrix();

    GLfloat noEmission[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, noEmission);

    if (areLightsOn) {
        glEnable(GL_LIGHT1); glEnable(GL_LIGHT2);
        GLfloat lightColor[] = { 1.0f, 1.0f, 0.9f, 1.0f };
        GLfloat spotDirection[] = { 0.0f, -0.2f, 1.0f };
        GLfloat lightPos1[] = { -lightX, lightY, lightZ, 1.0f };
        glLightfv(GL_LIGHT1, GL_POSITION, lightPos1); glLightfv(GL_LIGHT1, GL_DIFFUSE, lightColor); glLightfv(GL_LIGHT1, GL_SPECULAR, lightColor);
        glLightfv(GL_LIGHT1, GL_SPOT_DIRECTION, spotDirection); glLightf(GL_LIGHT1, GL_SPOT_CUTOFF, 30.0f); glLightf(GL_LIGHT1, GL_SPOT_EXPONENT, 10.0f);
        GLfloat lightPos2[] = { lightX, lightY, lightZ, 1.0f };
        glLightfv(GL_LIGHT2, GL_POSITION, lightPos2); glLightfv(GL_LIGHT2, GL_DIFFUSE, lightColor); glLightfv(GL_LIGHT2, GL_SPECULAR, lightColor);
        glLightfv(GL_LIGHT2, GL_SPOT_DIRECTION, spotDirection); glLightf(GL_LIGHT2, GL_SPOT_CUTOFF, 30.0f); glLightf(GL_LIGHT2, GL_SPOT_EXPONENT, 10.0f);
    }
    else {
        glDisable(GL_LIGHT1); glDisable(GL_LIGHT2);
    }
}



void drawTankBody() {
    // ---- 1. Đặt màu cho THÂN XE ----
    GLfloat bodyMatAmbient[] = { 0.15f, 0.2f, 0.1f, 1.0f };      // Xanh rêu tối
    GLfloat bodyMatDiffuse[] = { 0.3f, 0.4f, 0.2f, 1.0f };      // Xanh rêu chính
    GLfloat bodyMatSpecular[] = { 0.2f, 0.2f, 0.2f, 1.0f };     // Đốm sáng màu xám nhạt
    GLfloat bodyShininess[] = { 10.0f };                         // Độ bóng vừa phải

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, bodyMatAmbient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, bodyMatDiffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, bodyMatSpecular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, bodyShininess);

    float bottomWidth = 3.0f, topWidth = 2.0f, bottomLength = 5.0f, topLength = 3.5f, height = 1.5f;

    glPushMatrix();
    glTranslatef(0.0f, 1.0f, 0.0f);

    // ---- Vẽ thân xe chính với đầy đủ Vector Pháp tuyến (Normals) ----
    glBegin(GL_QUADS);
    // Mặt trước
    glNormal3f(0.0f, 0.447f, 0.894f);
    glVertex3f(-bottomWidth / 2, 0.0f, bottomLength / 2); glVertex3f(bottomWidth / 2, 0.0f, bottomLength / 2); glVertex3f(topWidth / 2, height, topLength / 2); glVertex3f(-topWidth / 2, height, topLength / 2);

    // Mặt sau
    glNormal3f(0.0f, 0.447f, -0.894f);
    glVertex3f(bottomWidth / 2, 0.0f, -bottomLength / 2); glVertex3f(-bottomWidth / 2, 0.0f, -bottomLength / 2); glVertex3f(-topWidth / 2, height, -topLength / 2); glVertex3f(topWidth / 2, height, -topLength / 2);

    // Mặt trái
    glNormal3f(-0.948f, 0.316f, 0.0f);
    glVertex3f(-bottomWidth / 2, 0.0f, -bottomLength / 2); glVertex3f(-bottomWidth / 2, 0.0f, bottomLength / 2); glVertex3f(-topWidth / 2, height, topLength / 2); glVertex3f(-topWidth / 2, height, -topLength / 2);

    // Mặt phải
    glNormal3f(0.948f, 0.316f, 0.0f);
    glVertex3f(bottomWidth / 2, 0.0f, bottomLength / 2); glVertex3f(bottomWidth / 2, 0.0f, -bottomLength / 2); glVertex3f(topWidth / 2, height, -topLength / 2); glVertex3f(topWidth / 2, height, topLength / 2);

    // Mặt trên
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-topWidth / 2, height, topLength / 2); glVertex3f(topWidth / 2, height, topLength / 2); glVertex3f(topWidth / 2, height, -topLength / 2); glVertex3f(-topWidth / 2, height, -topLength / 2);

    // Mặt đáy
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-bottomWidth / 2, 0.0f, -bottomLength / 2); glVertex3f(bottomWidth / 2, 0.0f, -bottomLength / 2); glVertex3f(bottomWidth / 2, 0.0f, bottomLength / 2); glVertex3f(-bottomWidth / 2, 0.0f, bottomLength / 2);
    glEnd();

    drawAndSetupHeadlights();

    // ---- 2. Đặt màu và vẽ TẤM CHẮN BÙN ----
    GLfloat sidePlateMat[] = { 0.15f, 0.2f, 0.1f, 1.0f }; // Màu xanh rêu
    GLfloat noSpecular[] = { 0.0f, 0.0f, 0.0f, 1.0f };     // Không bóng

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE, sidePlateMat);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, noSpecular);

    float sidePlateWidth = bottomWidth / 4.0f, sidePlateHeight = 0.15f, sidePlateLength = bottomLength, sidePlateY = 0.5f, sideOffset = (bottomWidth / 2.0f) + (sidePlateWidth / 2.0f);
    glPushMatrix(); glTranslatef(-sideOffset, sidePlateY, 0.0f); glScalef(sidePlateWidth, sidePlateHeight, sidePlateLength + 2.0f); glutSolidCube(1.0); glPopMatrix();
    glPushMatrix(); glTranslatef(sideOffset, sidePlateY, 0.0f); glScalef(sidePlateWidth, sidePlateHeight, sidePlateLength + 2.0f); glutSolidCube(1.0); glPopMatrix();

    // ---- 3. Vẽ các bộ phận còn lại ----
    drawTracks(bottomWidth, bottomLength);
    drawWheelCover(bottomWidth, bottomLength);
    drawTurretBase();
    drawTurret(1.0f, 1.2f, 0.4f, 1.6f);
    glPopMatrix();
    drawExhaustPipe();

    glTranslatef(1.0f, 2.5f, -2.0f);
    drawSmoke();
}

// ===================================================================
// CÁC HÀM CẬP NHẬT TRẠNG THÁI (UPDATE FUNCTIONS)
// ===================================================================

void updateTank() {
    if (!isPlayerTankAlive) return;
    GLfloat rotationStep = 0.5f;
    GLfloat moveStep = 0.1f;

    if (aPressed && !dPressed) tankAngle += rotationStep;
    else if (dPressed && !aPressed) tankAngle -= rotationStep;

    bool isTryingToMove = (wPressed && !sPressed) || (sPressed && !wPressed);

    if (isTryingToMove) {
        float potentialX = moveX;
        float potentialZ = moveZ;

        if (wPressed) {
            potentialX += moveStep * sin(tankAngle * M_PI / 180.0f);
            potentialZ += moveStep * cos(tankAngle * M_PI / 180.0f);
        }
        else {
            potentialX -= moveStep * sin(tankAngle * M_PI / 180.0f);
            potentialZ -= moveStep * cos(tankAngle * M_PI / 180.0f);
        }

        bool collision = false;
        float tankCollisionDist = 6.0f;

        if (aiTankAlive && fabs(potentialX - aiTankX) < tankCollisionDist && fabs(potentialZ - aiTankZ) < tankCollisionDist) {
            collision = true;
        }
        if (staticTankAlive && fabs(potentialX - staticTankX) < tankCollisionDist && fabs(potentialZ - staticTankZ) < tankCollisionDist) {
            collision = true;
        }

        // --- BẮT ĐẦU KHỐI VA CHẠM CÂY ---
        // Đảm bảo khối này nằm ở đây, trước khi kiểm tra !collision
        if (!collision) { // Chỉ kiểm tra va chạm cây nếu chưa va chạm xe khác
            float treeCollisionRadius = 2.5f; // Tăng bán kính va chạm lên một chút
            for (const auto& tree : forest) {
                if (tree.isStanding) {
                    float dist = sqrt(pow(potentialX - tree.x, 2) + pow(potentialZ - tree.z, 2));
                    if (dist < treeCollisionRadius) {
                        collision = true;
                        break;
                    }
                }
            }
        }
        // --- KẾT THÚC KHỐI VA CHẠM CÂY ---

        if (!collision) {
            moveX = potentialX;
            moveZ = potentialZ;

            if (wPressed) {
                wheelRotation += 4.0f;
                trackOffset -= 0.1f;
            }
            else {
                wheelRotation -= 4.0f;
                trackOffset += 0.1f;
            }
        }
    }

    if (trackOffset > 1.0f) trackOffset -= 1.0f;
    if (trackOffset < 0.0f) trackOffset += 1.0f;
}

void updateAITank() {
    if (!aiTankAlive) return;

    long currentTime = glutGet(GLUT_ELAPSED_TIME);
    if (currentTime - lastAIFireTime > aiFireInterval) {
        aiFireBullet();
        lastAIFireTime = currentTime;
    }

    aiStateTimer += 0.1f;

    switch (aiState) {
    case 0:
    {
        float moveStep = 0.05f;
        float potentialX = aiTankX + moveStep * sin(aiTankAngle * M_PI / 180.0f);
        float potentialZ = aiTankZ + moveStep * cos(aiTankAngle * M_PI / 180.0f);

        bool collision = false;
        float tankCollisionDist = 6.0f;

        if (fabs(potentialX - moveX) < tankCollisionDist && fabs(potentialZ - moveZ) < tankCollisionDist) {
            collision = true;
        }
        if (staticTankAlive && fabs(potentialX - staticTankX) < tankCollisionDist && fabs(potentialZ - staticTankZ) < tankCollisionDist) {
            collision = true;
        }

        // --- BẮT ĐẦU KHỐI VA CHẠM CÂY CHO AI ---
        if (!collision) {
            float treeCollisionRadius = 2.5f; // Tăng bán kính va chạm
            for (const auto& tree : forest) {
                if (tree.isStanding) {
                    float dist = sqrt(pow(potentialX - tree.x, 2) + pow(potentialZ - tree.z, 2));
                    if (dist < treeCollisionRadius) {
                        collision = true;
                        break;
                    }
                }
            }
        }
        // --- KẾT THÚC KHỐI VA CHẠM CÂY CHO AI ---

        if (!collision) {
            aiTankX = potentialX;
            aiTankZ = potentialZ;
        }
        else {
            aiState = 1;
            aiStateTimer = 0;
        }
    }

    if (aiStateTimer > 50) {
        aiState = 1;
        aiStateTimer = 0;
    }
    break;
    case 1:
        aiTankAngle -= 0.25f;
        if (aiStateTimer > 45) {
            aiState = 0;
            aiStateTimer = 0;
        }
        break;
    }
}

void createExplosion(float x, float y, float z) {
    Explosion e;
    e.active = true;
    for (int i = 0; i < 150; i++) {
        ExplosionParticle p;
        p.x = x; p.y = y; p.z = z;
        p.vx = ((rand() % 200) - 100) / 100.0f * 0.6f;
        p.vy = ((rand() % 100) / 100.0f) * 0.8f;
        p.vz = ((rand() % 200) - 100) / 100.0f * 0.6f;
        p.size = 0.4f;
        p.alpha = 1.0f;
        p.r = 1.0f;
        p.g = 0.3f + ((rand() % 40) / 100.0f);
        p.b = 0.0f;
        e.particles.push_back(p);
    }
    explosions.push_back(e);
}

void updateBullets() {
    for (auto& b : bullets) {
        if (!b.active) continue;

        b.x += b.vx;
        b.y += b.vy;
        b.z += b.vz;
        b.vy -= gravity;
        // Kiểm tra va chạm với xe người chơi
        if (isPlayerTankAlive && b.owner == AI &&
            fabs(b.x - moveX) < 4.0f &&
            fabs(b.y - 2.0f) < 4.0f && // Tăng hitbox cho khớp với xe
            fabs(b.z - moveZ) < 4.0f)
        {
            // 1. Tạo vụ nổ tại vị trí người chơi
            createExplosion(moveX, 2.0f, moveZ);

            // 2. Thay đổi trạng thái người chơi
            isPlayerTankAlive = false;

            // 3. Lưu lại thời gian và vị trí bị phá hủy để hồi sinh
            playerDestructionTime = glutGet(GLUT_ELAPSED_TIME);
            playerRespawnX = moveX;
            playerRespawnZ = moveZ;
            playerRespawnAngle = tankAngle;

            // 4. Hủy viên đạn
            b.active = false;
            continue; // Chuyển sang xử lý viên đạn tiếp theo
        }
        // === KẾT THÚC KHỐI MÃ MỚI ===


        if (b.y < 0.0f) {
            createExplosion(b.x, 0.0f, b.z);
            b.active = false;
            continue;
        }
        if (staticTankAlive && fabs(b.x - staticTankX) < 3.0f && fabs(b.y - staticTankY) < 4.0f && fabs(b.z - staticTankZ) < 3.0f) {
            createExplosion(staticTankX, staticTankY + 1.5f, staticTankZ);
            staticTankAlive = false;
            staticDestructionTime = glutGet(GLUT_ELAPSED_TIME);
            b.active = false;
            continue;
        }
        if (aiTankAlive && b.owner != AI && fabs(b.x - aiTankX) < 3.0f && fabs(b.y - 0.7f) < 4.0f && fabs(b.z - aiTankZ) < 3.0f) {
            createExplosion(aiTankX, 0.7f + 1.5f, aiTankZ);
            aiTankAlive = false;
            aiDestructionTime = glutGet(GLUT_ELAPSED_TIME);
            b.active = false;
            continue;
        }
        // Thêm đoạn này vào trong vòng lặp của hàm updateBullets()
        bool bulletHitSomething = false;
        float treeHitboxRadius = 1.5f;
        float treeHitboxHeight = 8.0f;
        for (auto& tree : forest) {
            if (tree.isStanding) {
                float dist = sqrt(pow(b.x - tree.x, 2) + pow(b.z - tree.z, 2));
                if (dist < treeHitboxRadius && b.y > 0 && b.y < treeHitboxHeight) {
                    createExplosion(tree.x, 3.0f, tree.z);
                    tree.isStanding = false;

                    float len = sqrt(b.vx * b.vx + b.vz * b.vz);
                    if (len > 0) {
                        tree.fallAxisX = -b.vz / len;
                        tree.fallAxisZ = b.vx / len;
                    }

                    b.active = false;
                    bulletHitSomething = true;
                    break;
                }
            }
        }
        if (bulletHitSomething) continue; // Bỏ qua các va chạm khác nếu đạn đã trúng cây
    }
}

void updateExplosions() {
    for (auto& e : explosions) {
        if (!e.active) continue;
        bool stillVisible = false;
        for (auto& p : e.particles) {
            p.x += p.vx;
            p.y += p.vy;
            p.z += p.vz;
            p.vy -= 0.001f;
            p.size *= 0.99f;
            p.alpha -= 0.005f;
            if (p.alpha > 0.0f) stillVisible = true;
        }
        if (!stillVisible) e.active = false;
    }
}

void updateParticles() { // Khói
    for (int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].y += particles[i].vy;
        particles[i].size += 0.001f;
        particles[i].alpha -= 0.005f;
        if (particles[i].alpha <= 0.0f) {
            particles[i].x = ((rand() % 100) - 50) / 500.0f;
            particles[i].y = 0.0f;
            particles[i].z = ((rand() % 100) - 50) / 500.0f;
            particles[i].vy = 0.01f + ((rand() % 100) / 10000.0f);
            particles[i].size = 0.1f;
            particles[i].alpha = 1.0f;
        }
    }
}

void updateDustParticles() {
    // --- PHẦN 1: TẠO RA HẠT BỤI MỚI MỖI KHUNG HÌNH ---
    const int PARTICLES_PER_FRAME = 4; // Số hạt bụi mới được tạo ra mỗi khung hình

    // Tạo bụi cho người chơi nếu đang di chuyển
    bool playerIsMoving = wPressed || sPressed || aPressed || dPressed;
    if (playerIsMoving) {
        for (int i = 0; i < PARTICLES_PER_FRAME; i++) {
            // Lấy vị trí hạt bụi tiếp theo trong "vùng" của người chơi
            int p_index = nextPlayerDustIndex;

            // Thiết lập các thuộc tính cho hạt bụi mới
            int zone = p_index % 4;
            float side = (zone < 2) ? -2.0f : 2.0f;
            float length = (zone % 2 == 0) ? 1.5f : -1.5f;
            dustParticles[p_index].x = side + ((rand() % 100) - 50) / 100.0f;
            dustParticles[p_index].z = length + ((rand() % 100) - 50) / 100.0f;
            dustParticles[p_index].y = -0.7f;
            dustParticles[p_index].vx = 0.0f;
            dustParticles[p_index].vy = ((rand() % 10) / 1000.0f) + 0.005f;
            dustParticles[p_index].vz = (sPressed) ? 0.15f : -0.15f;
            dustParticles[p_index].size = 0.1f + ((rand() % 10) / 100.0f);
            dustParticles[p_index].alpha = 0.7f; // Tăng alpha ban đầu cho đậm hơn
            dustParticles[p_index].zone = zone;

            // Chuyển sang vị trí tiếp theo cho khung hình sau
            nextPlayerDustIndex++;
            if (nextPlayerDustIndex >= MAX_DUST_PARTICLES / 2) {
                nextPlayerDustIndex = 0;
            }
        }
    }

    // Tạo bụi cho xe AI nếu đang di chuyển
    bool aiIsMoving = aiTankAlive;
    if (aiIsMoving) {
        for (int i = 0; i < PARTICLES_PER_FRAME; i++) {
            // Lấy vị trí hạt bụi tiếp theo trong "vùng" của AI
            int p_index = nextAIDustIndex;

            // Thiết lập các thuộc tính
            int zone = p_index % 4;
            float side = (zone < 2) ? -2.0f : 2.0f;
            float length = (zone % 2 == 0) ? 1.5f : -1.5f;
            dustParticles[p_index].x = side + ((rand() % 100) - 50) / 100.0f;
            dustParticles[p_index].z = length + ((rand() % 100) - 50) / 100.0f;
            dustParticles[p_index].y = -0.7f;
            dustParticles[p_index].vx = 0.0f;
            dustParticles[p_index].vy = ((rand() % 10) / 1000.0f) + 0.005f;
            dustParticles[p_index].vz = -0.15f; // Xe AI luôn tiến
            dustParticles[p_index].size = 0.1f + ((rand() % 10) / 100.0f);
            dustParticles[p_index].alpha = 0.7f;
            dustParticles[p_index].zone = zone;

            // Chuyển sang vị trí tiếp theo cho khung hình sau
            nextAIDustIndex++;
            if (nextAIDustIndex >= MAX_DUST_PARTICLES) {
                nextAIDustIndex = MAX_DUST_PARTICLES / 2;
            }
        }
    }

    // --- PHẦN 2: CẬP NHẬT TẤT CẢ CÁC HẠT ĐANG HOẠT ĐỘNG ---
    for (int i = 0; i < MAX_DUST_PARTICLES; i++) {
        if (dustParticles[i].alpha > 0.0f) {
            dustParticles[i].x += dustParticles[i].vx;
            dustParticles[i].y += dustParticles[i].vy;
            dustParticles[i].z += dustParticles[i].vz;

            // Giảm độ mờ và kích thước
            dustParticles[i].alpha -= 0.015f; // Giảm tốc độ mờ đi để hiệu ứng tồn tại lâu hơn
            if (dustParticles[i].size > 0.02f) {
                dustParticles[i].size -= 0.001f;
            }
        }
    }
}

void fireBullet() {
    Bullet b;
    // --- Tính toán vị trí chính xác ---
    float distance = 5.5f; // Đảm bảo giá trị này giống hệt trong drawTrajectory
    float finalAngleRad = (tankAngle + turretYaw) * M_PI / 180.0f;

    b.x = moveX + distance * sin(finalAngleRad);
    b.y = 2.75f;
    b.z = moveZ + distance * cos(finalAngleRad);

    float speed = 0.8f;
    float barrelPitchRad = barrelPitch * M_PI / 180.0f;
    b.vx = speed * sin(finalAngleRad) * cos(barrelPitchRad);
    b.vy = speed * sin(barrelPitchRad);
    b.vz = speed * cos(finalAngleRad) * cos(barrelPitchRad);

    b.active = true;
    b.owner = PLAYER;
    bullets.push_back(b);
    isMuzzleFlashActive = true;
    muzzleFlashTimer = 5;
}

void aiFireBullet() {
    if (!aiTankAlive) return;

    Bullet b;
    // --- Tính toán vị trí chính xác ---
    float distance = 5.5f; // Khoảng cách từ tâm xe ra đầu nòng
    float finalAngleRad = aiTankAngle * M_PI / 180.0f;

    b.x = aiTankX + distance * sin(finalAngleRad);
    b.y = 2.75f;
    b.z = aiTankZ + distance * cos(finalAngleRad);

    float speed = 0.5f;
    float aiBarrelPitch = 5.0f; // Góc bắn của AI
    float aiBarrelPitchRad = aiBarrelPitch * M_PI / 180.0f;
    b.vx = speed * sin(finalAngleRad) * cos(aiBarrelPitchRad);
    b.vy = speed * sin(aiBarrelPitchRad);
    b.vz = speed * cos(finalAngleRad) * cos(aiBarrelPitchRad);

    b.active = true;
    b.owner = AI;
    bullets.push_back(b);
    isAIMuzzleFlashActive = true;
    aiMuzzleFlashTimer = 5;
}


// ===================================================================
// CÁC HÀM XỬ LÝ SỰ KIỆN (EVENT HANDLERS)
// ===================================================================
void initForest() {
    for (int i = 0; i < NUM_TREES; i++) {
        PineTree tree;
        do {
            tree.x = (rand() % 800) - 400;
            tree.z = (rand() % 800) - 400;
        } while (fabs(tree.x) < 30 && fabs(tree.z) < 30); // Tránh vùng trung tâm

        tree.y = 2.0f;
        tree.isStanding = true;
        tree.fallAngle = 0.0f;
        tree.fallAxisX = 1.0f;
        tree.fallAxisZ = 0.0f;
        forest.push_back(tree);
    }
}
void updateForest() {
    for (auto& tree : forest) {
        if (!tree.isStanding && tree.fallAngle < 90.0f) {
            tree.fallAngle += 1.5f; // Tốc độ cây đổ
            if (tree.fallAngle > 90.0f) {
                tree.fallAngle = 90.0f;
            }
        }
    }
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case 'w': case 'W': wPressed = true; break;
    case 's': case 'S': sPressed = true; break;
    case 'a': case 'A': aPressed = true; break;
    case 'd': case 'D': dPressed = true; break;
    case 'l': case 'L': areLightsOn = !areLightsOn; break;
    case 'n': case 'N': isNight = !isNight; break; // Bấm 'n' để chuyển đổi ngày/đêm
    case 13: // Enter
        if (!showTrajectory) {
            showTrajectory = true;
            readyToFire = true;
        }
        else {
            if (readyToFire) {
                fireBullet();
                showTrajectory = false;
                readyToFire = false;
            }
        }
        break;
    }
    glutPostRedisplay();
}

void keyboardUp(unsigned char key, int x, int y) {
    switch (key) {
    case 'w': case 'W': wPressed = false; break;
    case 's': case 'S': sPressed = false; break;
    case 'a': case 'A': aPressed = false; break;
    case 'd': case 'D': dPressed = false; break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    switch (key) {
    case GLUT_KEY_LEFT: turretYaw += 2.0f; break;
    case GLUT_KEY_RIGHT: turretYaw -= 2.0f; break;
    case GLUT_KEY_UP: if (barrelPitch < 20.0f) barrelPitch += 1.0f; break;
    case GLUT_KEY_DOWN: if (barrelPitch > -5.0f) barrelPitch -= 1.0f; break;
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            isMouseLeftDown = true;
            lastMouseX = x;
            lastMouseY = y;
        }
        else if (state == GLUT_UP) {
            isMouseLeftDown = false;
        }
    }
    else if (button == 3) cameraDistance -= 0.5f;
    else if (button == 4) cameraDistance += 0.5f;
    glutPostRedisplay();
}

void motion(int x, int y) {
    if (isMouseLeftDown) {
        cameraYaw += (x - lastMouseX) * 0.5f;
        cameraPitch += (y - lastMouseY) * 0.5f;

        if (cameraPitch > 89.0f) cameraPitch = 89.0f;
        if (cameraPitch < -89.0f) cameraPitch = -89.0f;

        lastMouseX = x;
        lastMouseY = y;
    }
    glutPostRedisplay();
}


// ===================================================================
// CÁC HÀM CHÍNH CỦA OPENGL (CORE OPENGL FUNCTIONS)
// ===================================================================

void setCamera() {
    float tankBaseX = moveX;
    float tankBaseY = 4.0f;
    float tankBaseZ = moveZ;

    float radYaw = cameraYaw * M_PI / 180.0f;
    float radPitch = cameraPitch * M_PI / 180.0f;
    float dirX = cos(radPitch) * sin(radYaw);
    float dirY = sin(radPitch);
    float dirZ = -cos(radPitch) * cos(radYaw);

    float cameraX = tankBaseX - dirX * cameraDistance;
    float cameraY = tankBaseY - dirY * cameraDistance;
    float cameraZ = tankBaseZ - dirZ * cameraDistance;

    gluLookAt(cameraX, cameraY, cameraZ, tankBaseX, tankBaseY, tankBaseZ, 0.0, 1.0, 0.0);
}

void init() {
    glClearColor(0.3f, 0.4f, 0.6f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_LIGHTING);


    // Ánh sáng mặt trời
    glEnable(GL_LIGHT0);
    GLfloat sunAmbient[] = { 0.5f, 0.5f, 0.5f, 1.0f };
    GLfloat sunDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat sunSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat sunDirection[] = { -1.0f, -1.0f, -0.5f, 0.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, sunAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, sunDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, sunSpecular);
    glLightfv(GL_LIGHT0, GL_POSITION, sunDirection);

    initParticles();
    initDustParticles();
    initClouds();
    initForest();
    initStars();
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(60.0, (GLfloat)w / (GLfloat)h, 1.0, 1000.0);
    glMatrixMode(GL_MODELVIEW);
}

void MyDisplay() {
    // =======================================================
    // --- BƯỚC 1: THIẾT LẬP MÔI TRƯỜNG NGÀY/ĐÊM ---
    // =======================================================
    if (isNight) {
        // Thiết lập cho ban đêm
        glClearColor(0.05f, 0.05f, 0.15f, 1.0f); // Màu xanh đen thẫm
        GLfloat nightAmbient[] = { 0.1f, 0.1f, 0.15f, 1.0f };
        GLfloat nightDiffuse[] = { 0.2f, 0.2f, 0.3f, 1.0f };
        glLightfv(GL_LIGHT0, GL_AMBIENT, nightAmbient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, nightDiffuse);
    }
    else {
        // Thiết lập cho ban ngày
        glClearColor(0.3f, 0.4f, 0.6f, 1.0f); // Màu trời xanh
        GLfloat sunAmbient[] = { 0.5f, 0.5f, 0.5f, 1.0f };
        GLfloat sunDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        glLightfv(GL_LIGHT0, GL_AMBIENT, sunAmbient);
        glLightfv(GL_LIGHT0, GL_DIFFUSE, sunDiffuse);
    }

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    setCamera();
    drawSky();

    // =======================================================
    // --- BƯỚC 2: SỬA LỖI Z-FIGHTING CHO MẶT ĐẤT ---
    // =======================================================
    // Đẩy mặt đất ra xa một chút để bóng có không gian được vẽ lên trên

    drawGround();


    drawForest();
    drawBullets();
    drawExplosions();
    if (showTrajectory) drawTrajectory();

    // Vẽ xe tăng người chơi
    if (isPlayerTankAlive) {
        glPushMatrix();
        glTranslatef(moveX, -0.25f, moveZ);
        glRotatef(tankAngle, 0.0f, 1.0f, 0.0f);
        g_isDrawingActiveTank = true;
        drawTankBody();
        g_isDrawingActiveTank = false;
        glPopMatrix();
    }
    // Vẽ xe tăng AI
    if (aiTankAlive) {
        glPushMatrix();
        glTranslatef(aiTankX, -0.25f, aiTankZ);
        glRotatef(aiTankAngle, 0.0f, 1.0f, 0.0f);

        float playerWheelRotation = wheelRotation;
        float playerTrackOffset = trackOffset;
        static float aiWheelRotation = 0.0f;
        static float aiTrackOffset = 0.0f;
        aiWheelRotation += 4.0f;
        aiTrackOffset -= 0.1f;
        wheelRotation = aiWheelRotation;
        trackOffset = aiTrackOffset;
        g_isDrawingAITank = true;
        drawTankBody();
        g_isDrawingAITank = false;
        wheelRotation = playerWheelRotation;
        trackOffset = playerTrackOffset;
        glPopMatrix();
    }

    // Vẽ xe tăng tĩnh
    if (staticTankAlive) {
        // SỬA LỖI: Thêm cặp ngoặc {} để tránh lỗi khai báo lại biến
        glPushMatrix();
        glTranslatef(staticTankX, -0.25f, staticTankZ);
        {
            float playerWheelRotation = wheelRotation;
            wheelRotation = 0.0f;
            drawTankBody();
            wheelRotation = playerWheelRotation;
        }
        glPopMatrix();
    }

    drawDust(moveX, moveZ, tankAngle, PLAYER_TANK);
    if (aiTankAlive) {
        drawDust(aiTankX, aiTankZ, aiTankAngle, AI_TANK);
    }

    glutSwapBuffers();
}

void updateScene() {
    long currentTime = glutGet(GLUT_ELAPSED_TIME);

    updateTank();
    updateAITank();
    updateBullets();
    updateExplosions();
    updateParticles();
    updateDustParticles();
    updateForest();

    // Logic hồi sinh người chơi
    if (!isPlayerTankAlive && (currentTime - playerDestructionTime > playerRespawnDelay)) {
        isPlayerTankAlive = true; // Hồi sinh

        // Đặt lại vị trí xe về nơi nó bị phá hủy
        moveX = playerRespawnX;
        moveZ = playerRespawnZ;
        tankAngle = playerRespawnAngle;
    }
    // Logic hồi sinh xe AI
    if (!aiTankAlive && (currentTime - aiDestructionTime > aiRespawnDelay)) {
        aiTankAlive = true; // Hồi sinh
        // Đặt lại vị trí và trạng thái về ban đầu
        aiTankX = initialAITankX;
        aiTankZ = initialAITankZ;
        aiTankAngle = 90.0f;
        aiState = 0; // Reset trạng thái về "đi thẳng"
        aiStateTimer = 0;
    }
    // Logic hồi sinh xe tĩnh
    if (!staticTankAlive && (currentTime - staticDestructionTime > staticRespawnDelay)) {
        staticTankAlive = true; // Hồi sinh
    }

    flagWave += 0.1f;

    // LOGIC DI CHUYỂN MÂY
    cloudDrift += 0.02f; // Tốc độ mây trôi
    if (cloudDrift > 400) { // Nếu mây trôi quá xa, reset lại
        cloudDrift = -400;
    }

    if (muzzleFlashTimer > 0) {
        muzzleFlashTimer--;
    }
    else {
        isMuzzleFlashActive = false;
    }
    if (aiMuzzleFlashTimer > 0) {
        aiMuzzleFlashTimer--;
    }
    else {
        isAIMuzzleFlashActive = false;
    }


    glutPostRedisplay();
}


// ===================================================================
// HÀM MAIN
// ===================================================================

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(900, 600);
    glutInitWindowPosition(0, 0);
    glutCreateWindow("Tank with Free Orbit Camera");

    init();

    glutDisplayFunc(MyDisplay);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutKeyboardFunc(keyboard);
    glutKeyboardUpFunc(keyboardUp);
    glutSpecialFunc(specialKeys);
    glutIdleFunc(updateScene);

    glutMainLoop();
    return 0;
}