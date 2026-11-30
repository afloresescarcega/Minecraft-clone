#ifndef RENDER_PASS_H
#define RENDER_PASS_H

#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include "shader_uniform.h"

struct RenderInputMeta;

class RenderPassError : public std::runtime_error {
public:
	using std::runtime_error::runtime_error;
};

template <typename Vec>
const float* floatBufferData(const std::vector<Vec>& values)
{
	return values.empty() ? nullptr : &values.front().x;
}

class RenderDataInput {
public:
	RenderDataInput();
	~RenderDataInput();

	void assign(int position,
	            const std::string& name,
	            const float* data,
	            size_t nelements,
	            size_t element_length,
	            int element_type);
	void assignIndex(const glm::uvec3* data, size_t nelements, size_t element_length);

	int getNBuffers() const;
	const RenderInputMeta& getBufferMeta(int i) const;
	bool hasIndex() const { return has_index_; }
	const RenderInputMeta& getIndexMeta() const { return *index_meta_; }
private:
	std::vector<RenderInputMeta> meta_;
	std::shared_ptr<RenderInputMeta> index_meta_;
	bool has_index_ = false;
};

class RenderPass {
public:
	RenderPass(int vao,
	           const RenderDataInput& input,
	           const std::vector<const char*>& shaders,
	           const std::vector<ShaderUniformPtr>& uniforms,
	           const std::vector<const char*>& output);
	~RenderPass();

	void updateVBO(int position, const float* data, size_t nelement);
	void setup();
private:
	int vao_;
	RenderDataInput input_;
	std::vector<ShaderUniformPtr> uniforms_;
	std::vector<unsigned> glbuffers_;
	std::vector<unsigned> unilocs_;
	unsigned vs_ = 0;
	unsigned fs_ = 0;
	unsigned sp_ = 0;

	static unsigned compileShader(const char*, int type);
	static std::map<const char*, unsigned> shader_cache_;
};

#endif
