#include <GL/glew.h>
#include <debuggl.h>
#include "shader_uniform.h"

void bindUniform(unsigned loc, float scalar) { glUniform1f(loc, scalar); }
void bindUniform(unsigned loc, const glm::vec3& vec) { CHECK_GL_ERROR(glUniform3fv(loc, 1, &vec[0])); }
void bindUniform(unsigned loc, const glm::vec4& vec) { glUniform4fv(loc, 1, &vec[0]); }
void bindUniform(unsigned loc, const glm::mat4& mat) { glUniformMatrix4fv(loc, 1, GL_FALSE, &mat[0][0]); }

void TextureCombo::bind(unsigned loc)
{
	CHECK_GL_ERROR(glActiveTexture(GL_TEXTURE0 + texture_unit));
	CHECK_GL_ERROR(glBindTexture(GL_TEXTURE_2D, texture_source()));
	CHECK_GL_ERROR(glBindSampler(texture_unit, sampler_source()));
	CHECK_GL_ERROR(glUniform1i(loc, static_cast<GLint>(texture_unit)));
}

std::shared_ptr<TextureCombo>
make_texture(const std::string& name,
             std::function<unsigned()> sampler_source,
             unsigned texture_unit,
             std::function<unsigned()> texture_source)
{
	auto ret = std::make_shared<TextureCombo>();
	ret->name = name;
	ret->sampler_source = std::move(sampler_source);
	ret->texture_unit = texture_unit;
	ret->texture_source = std::move(texture_source);
	return ret;
}
