#include <shengine/shengine.h>

int main()
{
	// setup main objects
	sh::Window window(1280, 720, "shengine demo");
	sh::Input input(window);
	sh::Renderer renderer;
	sh::Camera camera(glm::vec3(0.f, 3.f, 8.f));

	// create directional light
	sh::LightSet lights;
	lights.directional.push_back(sh::DirectionalLight{});

	// a static ground
	sh::Plane ground({}, sh::Transform{}, sh::Material::fromColour(glm::vec3(0.35f, 0.4f, 0.35f)));
	ground.makeStatic();

	// a red cube with gravity applied
	sh::Cube cube(sh::Transform{ glm::vec3(0.f, 5.f, 0.f) }, sh::Material::fromColour(glm::vec3(1.f, 0.f, 0.f)));
	cube.enablePhysics();
	cube.physics.bounciness = 0.4f;

	// setup physics
	sh::PhysicsWorld world;
	world.add(ground);
	world.add(cube);

	// hide cursor
	window.setCursorCaptured(true);

	// game loop
	while (window.isOpen())
	{
		window.beginFrame();

		// close game
		if (input.isKeyPressed(sh::Key::Escape)) window.close();
		camera.processInput(input, window.deltaTime());
		world.step(window.deltaTime());

		// render objects
		renderer.clear(glm::vec4(0.f));
		renderer.begin(camera, window.aspectRatio(), lights);
		renderer.draw(ground);
		renderer.draw(cube);
		renderer.end();

		window.endFrame();
	}
}