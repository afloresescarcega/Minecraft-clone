#include <GL/glew.h>
#include "render_pass.h"
#include <debuggl.h>
#include <iostream>

struct RenderInputMeta {
	int position = -1;
	std::string name;
	const float* data = nullptr;
	const glm::uvec3* index_data = nullptr;
	size_t nelements = 0;
	size_t element_length = 0;
	int element_type = 0;

	size_t getElementSize() const { return 4 * element_length; }
	RenderInputMeta() = default;
	RenderInputMeta(int _position, const std::string& _name, const float* _data,
	                size_t _nelements, size_t _element_length, int _element_type)
		: position(_position), name(_name), data(_data),
		  nelements(_nelements), element_length(_element_length), element_type(_element_type) {}
};

RenderDataInput::RenderDataInput() : index_meta_(std::make_shared<RenderInputMeta>()) {}
RenderDataInput::~RenderDataInput() = default;

void RenderDataInput::assign(int position, const std::string& name, const float* data,
                             size_t nelements, size_t element_length, int element_type)
{
	meta_.emplace_back(position, name, data, nelements, element_length, element_type);
}

void RenderDataInput::assignIndex(const glm::uvec3* data, size_t nelements, size_t element_length)
{
	has_index_ = true;
	index_meta_->index_data = data;
	index_meta_->nelements = nelements;
	index_meta_->element_length = element_length;
	index_meta_->element_type = GL_UNSIGNED_INT;
}

int RenderDataInput::getNBuffers() const { return static_cast<int>(meta_.size()); }
const RenderInputMeta& RenderDataInput::getBufferMeta(int i) const { return meta_[i]; }

RenderPass::RenderPass(int vao, const RenderDataInput& input,
                       const std::vector<const char*>& shaders,
                       const std::vector<ShaderUniformPtr>& uniforms,
                       const std::vector<const char*>& output)
	: vao_(vao), input_(input), uniforms_(uniforms)
{
	if (vao_ < 0) CHECK_GL_ERROR(glGenVertexArrays(1, reinterpret_cast<GLuint*>(&vao_)));
	CHECK_GL_ERROR(glBindVertexArray(vao_));

	vs_ = compileShader(shaders[0], GL_VERTEX_SHADER);
	fs_ = compileShader(shaders[2], GL_FRAGMENT_SHADER);
	CHECK_GL_ERROR(sp_ = glCreateProgram());
	glAttachShader(sp_, vs_);
	glAttachShader(sp_, fs_);

	const size_t nbuffer = static_cast<size_t>(input.getNBuffers()) + (input.hasIndex() ? 1 : 0);
	glbuffers_.resize(nbuffer);
	CHECK_GL_ERROR(glGenBuffers(static_cast<GLsizei>(nbuffer), glbuffers_.data()));
	for (int i = 0; i < input.getNBuffers(); i++) {
		const auto& meta = input.getBufferMeta(i);
		CHECK_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, glbuffers_[i]));
		CHECK_GL_ERROR(glBufferData(GL_ARRAY_BUFFER, meta.getElementSize() * meta.nelements, meta.data, GL_STATIC_DRAW));
		CHECK_GL_ERROR(glVertexAttribPointer(meta.position, static_cast<GLint>(meta.element_length), meta.element_type, GL_FALSE, 0, nullptr));
		CHECK_GL_ERROR(glEnableVertexAttribArray(meta.position));
		CHECK_GL_ERROR(glBindAttribLocation(sp_, meta.position, meta.name.c_str()));
	}
	for (size_t i = 0; i < output.size(); i++)
		CHECK_GL_ERROR(glBindFragDataLocation(sp_, static_cast<GLuint>(i), output[i]));
	glLinkProgram(sp_);
	CHECK_GL_PROGRAM_ERROR(sp_);

	if (input.hasIndex()) {
		const auto& meta = input.getIndexMeta();
		CHECK_GL_ERROR(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, glbuffers_.back()));
		CHECK_GL_ERROR(glBufferData(GL_ELEMENT_ARRAY_BUFFER, meta.getElementSize() * meta.nelements, meta.index_data, GL_STATIC_DRAW));
	}
	unilocs_.resize(uniforms.size());
	for (size_t i = 0; i < uniforms.size(); i++)
		CHECK_GL_ERROR(unilocs_[i] = glGetUniformLocation(sp_, uniforms[i]->name.c_str()));
}

RenderPass::~RenderPass() = default;

void RenderPass::updateVBO(int position, const float* data, size_t size)
{
	for (int i = 0; i < input_.getNBuffers(); i++) {
		const auto& meta = input_.getBufferMeta(i);
		if (meta.position == position) {
			CHECK_GL_ERROR(glBindBuffer(GL_ARRAY_BUFFER, glbuffers_[i]));
			CHECK_GL_ERROR(glBufferData(GL_ARRAY_BUFFER, size * meta.getElementSize(), data, GL_STATIC_DRAW));
			return;
		}
	}
	throw RenderPassError("updateVBO: can't find buffer with position " + std::to_string(position));
}

void RenderPass::setup()
{
	CHECK_GL_ERROR(glBindVertexArray(vao_));
	CHECK_GL_ERROR(glUseProgram(sp_));
	for (size_t i = 0; i < uniforms_.size(); i++)
		uniforms_[i]->bind(unilocs_[i]);
}

unsigned RenderPass::compileShader(const char* source_ptr, int type)
{
	if (!source_ptr) return 0;
	auto iter = shader_cache_.find(source_ptr);
	if (iter != shader_cache_.end()) return iter->second;
	GLuint ret = 0;
	CHECK_GL_ERROR(ret = glCreateShader(type));
	CHECK_GL_ERROR(glShaderSource(ret, 1, &source_ptr, nullptr));
	glCompileShader(ret);
	CHECK_GL_SHADER_ERROR(ret);
	shader_cache_[source_ptr] = ret;
	return ret;
}

std::map<const char*, unsigned> RenderPass::shader_cache_;
