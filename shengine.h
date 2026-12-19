#pragma once

// third-party types the game will commonly need
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// engine
#include "shengine/include/engine/camera.h"
#include "shengine/include/engine/cube.h"
#include "shengine/include/engine/mesh.h"
#include "shengine/include/engine/renderer.h"
#include "shengine/include/engine/shader.h"
#include "shengine/include/engine/texture.h"
#include "shengine/include/engine/transform.h"
#include "shengine/include/engine/window.h"
#include "shengine/include/engine/light.h"
#include "shengine/include/engine/material.h"
#include "shengine/include/engine/keys.h"
#include "shengine/include/engine/input.h"
#include "shengine/include/engine/model.h"
#include "shengine/include/engine/font.h"
#include "shengine/include/engine/text.h"
#include "shengine/include/engine/game_object.h"
#include "shengine/include/engine/primitives.h"
#include "shengine/include/engine/quad.h"
#include "shengine/include/engine/tri.h"
#include "shengine/include/engine/sphere.h"
#include "shengine/include/engine/plane.h"
#include "shengine/include/engine/noise.h"
#include "shengine/include/engine/physics_world.h"
#include "shengine/include/engine/particle.h"
#include "shengine/include/engine/instance_batch.h"
#include "shengine/include/engine/render_state.h"