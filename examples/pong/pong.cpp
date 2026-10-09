#include "../shengine.h"

int main()
{
	sh::Window window(1920, 1080, "pong");
	sh::Camera camera(glm::vec3(0.f, 0.f, 12.f));
	sh::Renderer renderer;
	sh::Input input(window);

	sh::Transform p1Transform{ .position = glm::vec3(8.f, 0.f, 0.f), .scale = glm::vec3(0.5f, 1.5f, 0.5f) };
	sh::Transform p2Transform{ .position = glm::vec3(-8.f, 0.f, 0.f), .scale = glm::vec3(0.5f, 1.5f, 0.5f) };
	sh::Transform ballTransform{ .scale = glm::vec3(0.5f) };
	sh::Material white{ glm::vec3(1.f, 1.f, 1.f) };

	sh::Cube paddle1(p1Transform, white);
	sh::Cube paddle2(p2Transform, white);
	sh::Sphere ball(ballTransform, white);

	// make the paddles a trigger so it detects collision
	paddle1.makeTrigger();
	paddle2.makeTrigger();

	// set ball physics, it should only react to collisions and no gravity
	ball.enablePhysics(false);
	float ballX = 12.f;
	ball.physics.velocity = glm::vec3(ballX, 0.f, 0.f);

	// create the physics world and add all game objects to it
	sh::PhysicsWorld world;
	world.add(paddle1);
	world.add(paddle2);
	world.add(ball);

	// handle ball collisions againsts paddles
	ball.onTriggerEnter = [](sh::GameObject& self, const sh::Collision& hit)
		{
			// get half of the height of the paddle
			const sh::GameObject& paddle = *hit.other;
			const float halfHeight = paddle.collider().halfSize.y;

			// get offset and clamp between -1 and 1
			float offset = (self.transform.position.y - paddle.transform.position.y) / halfHeight;
			offset = glm::clamp(offset, -1.f, 1.f);

			// 60 degrees at the coners
			const float angle = offset * glm::radians(60.f);

			// send away from the paddle
			const float dir = self.transform.position.x > paddle.transform.position.x ? 1.f : -1.f;

			// set the velocity of the ball
			const float speed = glm::length(self.physics.velocity);
			self.physics.velocity = glm::vec3(dir * glm::cos(angle), glm::sin(angle), 0.f) * speed;
		};

	// setup scores
	int score1 = 0, score2 = 0;

	// create score text
	auto font = std::make_shared<sh::Font>("assets/fonts/arial.ttf", 48);
	auto text = std::string(std::to_string(score1) + " : " + std::to_string(score2));
	sh::UIText score(font, text);
	score.anchor = sh::Anchor::Top;


	while (window.isOpen())
	{
		window.beginFrame();

		// close game
		if (input.isKeyPressed(sh::Key::Escape)) window.close();

		// reset ball - DEBUG
		if (input.isKeyPressed(sh::Key::R))
		{
			ball.transform.position = glm::vec3(0.f);
			ball.physics.velocity = glm::vec3(ballX, 0.f, 0.f);
			score1 = 0;
			score2 = 0;
		}

		// paddle 1 input
		if (input.isKeyPressed(sh::Key::W)) paddle1.transform.position.y += 0.2f;
		if (input.isKeyPressed(sh::Key::S)) paddle1.transform.position.y -= 0.2f;

		// paddle 2 input
		if (input.isKeyPressed(sh::Key::Up)) paddle2.transform.position.y += 0.2f;
		if (input.isKeyPressed(sh::Key::Down)) paddle2.transform.position.y -= 0.2f;

		// paddle max and min y
		auto y = 3.25f;
		if (paddle1.transform.position.y > y) paddle1.transform.position.y = y;
		if (paddle1.transform.position.y < -y) paddle1.transform.position.y = -y;
		if (paddle2.transform.position.y > y) paddle2.transform.position.y = y;
		if (paddle2.transform.position.y < -y) paddle2.transform.position.y = -y;

		// ball collisions with top and bottom
		if (ball.transform.position.y > y) ball.physics.velocity.y = -ball.physics.velocity.y;
		if (ball.transform.position.y < -y) ball.physics.velocity.y = -ball.physics.velocity.y;

		// increase scores and reset ball
		int x = 9.f;
		if (ball.transform.position.x > x)
		{
			score1 += 1;
			ball.transform.position = glm::vec3(0.f);
			ball.physics.velocity = glm::vec3(ballX, 0.f, 0.f);
		}
		if (ball.transform.position.x < -x) 
		{
			score2 += 1;
			ball.transform.position = glm::vec3(0.f);
			ball.physics.velocity = glm::vec3(ballX, 0.f, 0.f);
		}

		// update the score
		score.string = std::string(std::to_string(score1) + " : " + std::to_string(score2));

		// step the physics world
		world.step(window.deltaTime());

		renderer.clear(glm::vec4(0.f, 0.f, 0.f, 1.f));
		renderer.begin(camera, window.aspectRatio());
		renderer.draw(paddle1);
		renderer.draw(paddle2);
		renderer.draw(ball);
		renderer.draw(score);

		window.endFrame();
	}
}