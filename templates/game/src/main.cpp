#include <shengine/shengine.h>

int main()
{
	sh::Window window(1280, 720, "my game");
	sh::Input input(window);
	sh::Renderer renderer;
	sh::Camera camera(glm::vec3(0.f, 3.f, 8.f));

	// a sun, and the lights are handed to the renderer every frame
	sh::LightSet lights;
	lights.directional.push_back(sh::DirectionalLight{});

	// a static ground and a cube that falls onto it
	sh::Plane ground({}, sh::Transform{}, sh::Material::fromColour(glm::vec3(0.35f, 0.4f, 0.35f)));
	ground.makeStatic();

	sh::Cube cube(sh::Transform{ glm::vec3(0.f, 5.f, 0.f) }, sh::Material::fromColour(glm::vec3(0.9f, 0.3f, 0.2f)));
	cube.enablePhysics();
	cube.physics.bounciness = 0.4f;

	sh::PhysicsWorld world;
	world.add(ground);
	world.add(cube);

	while (window.isOpen())
	{
		window.beginFrame();

		if (input.isKeyPressed(sh::Key::Escape)) window.close();
		camera.processInput(input, window.deltaTime());
		world.step(window.deltaTime());

		renderer.clear(glm::vec4(0.1f, 0.1f, 0.15f, 1.f));
		renderer.begin(camera, window.aspectRatio(), lights);
		renderer.draw(ground);
		renderer.draw(cube);
		renderer.end();

		window.endFrame();
	}
}