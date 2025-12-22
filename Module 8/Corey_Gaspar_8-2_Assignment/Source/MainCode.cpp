// include libraries
#include <GLFW\glfw3.h>
#include "linmath.h"
#include <stdlib.h>
#include <stdio.h>
#include <conio.h>
#include <iostream>
#include <vector>
#include <windows.h>
#include <time.h>

using namespace std;

const float DEG2RAD = 3.14159 / 180;

void processInput(GLFWwindow* window);

enum BRICKTYPE { REFLECTIVE, DESTRUCTABLE };
enum ONOFF { ON, OFF };

// Brick class
class Brick {
public:
	float red, green, blue;
	float x, y, width;
	BRICKTYPE brick_type;
	ONOFF onoff;
	int hitCount;

	// Constructor initializes brick properties
	Brick(BRICKTYPE bt, float xx, float yy, float ww, float rr, float gg, float bb)
	{
		brick_type = bt;
		x = xx;
		y = yy;
		width = ww;
		red = rr;
		green = gg;
		blue = bb;
		onoff = ON;
		hitCount = 0;
	}

	// Draws the brick only if it is still active
	void drawBrick()
	{
		if (onoff == ON) {
			double halfside = width / 2.0;
			glColor3d(red, green, blue);
			glBegin(GL_POLYGON);
			glVertex2d(x + halfside, y + halfside);
			glVertex2d(x + halfside, y - halfside);
			glVertex2d(x - halfside, y - halfside);
			glVertex2d(x - halfside, y + halfside);
			glEnd();
		}
	}
};

// Circle class represents the ball in the game
class Circle {
public:
	float red, green, blue;
	float radius;
	float x, y;
	float speedX, speedY;
	bool active;

	// Constructor initializes ball properties
	Circle(float xx, float yy, float rad, float sX, float sY, float r, float g, float b)
	{
		x = xx;
		y = yy;
		radius = rad;
		speedX = sX;
		speedY = sY;
		red = r;
		green = g;
		blue = b;
		active = true;
	}

	// Moves the ball based on its current speed
	void MoveOneStep() {
		x += speedX;
		y += speedY;
	}

	// Handles collisions based on the size of the window
	void CheckWallCollision() {
		if (x - radius < -1) { x = -1 + radius; speedX = -speedX; }
		if (x + radius > 1) { x = 1 - radius; speedX = -speedX; }
		if (y + radius > 1) { y = 1 - radius; speedY = -speedY; }
		if (y - radius < -1) active = false;
	}

	// Handles collision with bricks
	void CheckCollision(Brick* brk) {
		if (brk->onoff != ON) return;

		float half = brk->width / 2.0f;
		if (x + radius > brk->x - half && x - radius < brk->x + half &&
			y + radius > brk->y - half && y - radius < brk->y + half)
		{
			float overlapX = min(x + radius - (brk->x - half),
				(brk->x + half) - (x - radius));
			float overlapY = min(y + radius - (brk->y - half),
				(brk->y + half) - (y - radius));

			// Bounce based on collision direction
			if (overlapX < overlapY)
				speedX = -speedX;
			else
				speedY = -speedY;
			if (brk->brick_type == DESTRUCTABLE) {
				brk->hitCount++;
				// Color changes per hit
				if (brk->hitCount == 1) {
					// First hit: yellow
					brk->red = 1.0f;
					brk->green = 1.0f;
					brk->blue = 0.0f;
				}
				else if (brk->hitCount == 2) {
					// Second hit: red
					brk->red = 1.0f;
					brk->green = 0.0f;
					brk->blue = 0.0f;
				}
				else if (brk->hitCount >= 3) {
					// Third hit: destroy brick
					brk->onoff = OFF;
				}
			}
		}
	}

	// Handles collision with the paddle and adjusts bounce angle
	void CheckCollisionWithPaddle(Brick* paddle) {
		float half = paddle->width / 2.0f;
		if (x + radius > paddle->x - half && x - radius < paddle->x + half &&
			y - radius < paddle->y + half && y + radius > paddle->y - half)
		{
			speedY = fabs(speedY);
			float hitPos = (x - paddle->x) / half;
			speedX = hitPos * 0.03f;
			y = paddle->y + half + radius; // prevent sticking
		}
	}
	
	// Draws the ball
	void DrawCircle() {
		if (!active) return;
		glColor3f(red, green, blue);
		glBegin(GL_POLYGON);
		for (int i = 0; i < 360; i++) {
			float deg = i * DEG2RAD;
			glVertex2f(x + cos(deg) * radius, y + sin(deg) * radius);
		}
		glEnd();
	}
};


// Global variables
vector<Circle> world;
vector<Brick> bricks;
Brick paddle(REFLECTIVE, 0.0f, -0.95f, 0.4f, 1.0f, 1.0f, 0.0f);
float paddleSpeed = 0.01f;


int main() {
	srand(static_cast<unsigned int>(time(NULL)));

	if (!glfwInit()) exit(EXIT_FAILURE);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
	GLFWwindow* window = glfwCreateWindow(640, 640, "Corey Gaspar - 8-2 Assignment", NULL, NULL);
	if (!window) { glfwTerminate(); exit(EXIT_FAILURE); }
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);

	// Create bricks in a grid
	float startX = -0.5f, startY = 0.8f;
	float brickSize = 0.2f;
	int rows = 2, cols = 5;
	for (int i = 0; i < rows; i++) {
		for (int j = 0; j < cols; j++) {
			float x = startX + j * (brickSize + 0.05f);
			float y = startY - i * (brickSize + 0.05f);
			BRICKTYPE type = (i + j) % 2 == 0 ? DESTRUCTABLE : REFLECTIVE;
			float r = type == DESTRUCTABLE ? 1.0f : 0.5f;
			float g = type == DESTRUCTABLE ? 0.5f : 0.5f;
			float b = type == DESTRUCTABLE ? 0.0f : 1.0f;
			bricks.emplace_back(type, x, y, brickSize, r, g, b);
		}
	}

	// Main Loop
	while (!glfwWindowShouldClose(window)) {
		// Setup viewport
		int width, height;
		glfwGetFramebufferSize(window, &width, &height);
		glViewport(0, 0, width, height);
		glClear(GL_COLOR_BUFFER_BIT);

		processInput(window);

		// Update and draw circles
		for (auto& c : world) {
			if (!c.active) continue;
			c.MoveOneStep();
			c.CheckWallCollision();
			c.CheckCollisionWithPaddle(&paddle);
			for (auto& b : bricks) c.CheckCollision(&b);
			c.DrawCircle();
		}

		// remove circles that go off screen at the bottom
		world.erase(remove_if(world.begin(), world.end(),
			[](Circle& c) { return !c.active; }), world.end());

		// Draw bricks
		for (auto& b : bricks) b.drawBrick();
		paddle.drawBrick();

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}

// Input handling
void processInput(GLFWwindow* window) {
	static bool spacePressed = false;

	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		glfwSetWindowShouldClose(window, true);

	// Paddle left/right
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
		paddle.x -= paddleSpeed;
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
		paddle.x += paddleSpeed;

	// Keep paddle inside screen
	if (paddle.x - paddle.width / 2 < -1.0f) paddle.x = -1.0f + paddle.width / 2;
	if (paddle.x + paddle.width / 2 > 1.0f)  paddle.x = 1.0f - paddle.width / 2;

	// Spawn new ball
	if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
		if (!spacePressed) {
			spacePressed = true;

			// Bright visible color
			float r = 1.0f;
			float g = 1.0f;
			float b = 1.0f;

			float radius = 0.025f;
			float speedX = ((rand() % 100) - 50) / 20000.0f;  // random X between -0.0025 and 0.0025
			float speedY = 0.005f;  // slow upward speed

			Circle newCircle(paddle.x, paddle.y + paddle.width / 2 + radius + 0.01f, radius, speedX, speedY, r, g, b);
			world.push_back(newCircle);
		}
	}
	else spacePressed = false;

}