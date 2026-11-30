#ifndef SHADER_UNIFORM_H
#define SHADER_UNIFORM_H

#include <GL/glew.h>
#include <debuggl.h>
#include <functional>
#include <glm/glm.hpp>
#include <iostream>
#include <memory>
#include <string>

void bindUniform(unsigned, float);
void bindUniform(unsigned, const glm::vec3&);
void bindUniform(unsigned, const glm::vec4&);
void bindUniform(unsigned, const glm::mat4&);

struct ShaderUniformBase {
	std::string name;
	virtual ~ShaderUniformBase() = default;
	virtual void bind(unsigned loc) = 0;
};

using ShaderUniformPtr = std::shared_ptr<ShaderUniformBase>;

template<typename T>
struct ShaderUniform : public ShaderUniformBase {
	std::function<T()> data_source;

	ShaderUniform(const std::string& uniform_name, std::function<T()> func)
		: data_source(std::move(func)) {
		name = uniform_name;
	}

	void bind(unsigned loc) override {
		CHECK_GL_ERROR(bindUniform(loc, data_source()));
	}
};

template<typename T>
ShaderUniformPtr make_uniform(const std::string& name, std::function<T()> func)
{
	return std::make_shared<ShaderUniform<T>>(name, std::move(func));
}

struct TextureCombo : public ShaderUniformBase {
	std::function<unsigned()> sampler_source;
	unsigned texture_unit = 0;
	std::function<unsigned()> texture_source;
	void bind(unsigned loc) override;
};

std::shared_ptr<TextureCombo>
make_texture(const std::string& name,
             std::function<unsigned()> sampler_source,
             unsigned texture_unit,
             std::function<unsigned()> texture_source);

#endif
