#include "pch.h"
#include "Pipeline.h"
#include "Shader.h"

namespace STR_FALL
{
	Pipeline::~Pipeline()
	{
		if (m_GPUDevice && m_GPUPipeline) { SDL_ReleaseGPUGraphicsPipeline(m_GPUDevice, m_GPUPipeline); }
	}

	bool Pipeline::Create(const Shader& vertexShader, const Shader& fragmentShader, SDL_GPUDevice* gpuDevice, SDL_Window* window)
	{
		m_GPUDevice = gpuDevice;
		m_name = vertexShader.m_name + " " + fragmentShader.m_name;

		std::array colorTargetDescriptions{
		 SDL_GPUColorTargetDescription{
		  .format = SDL_GetGPUSwapchainTextureFormat(m_GPUDevice, window),
		  .blend_state = SDL_GPUColorTargetBlendState{
		   .src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA,
		   .dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA,
		   .color_blend_op = SDL_GPU_BLENDOP_ADD,
		   .src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE,
		   .dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO,
		   .alpha_blend_op = SDL_GPU_BLENDOP_ADD,
		   .enable_blend = true
		  }
		 }
		};
		
		SDL_GPUGraphicsPipelineCreateInfo pipelineCreateInfo{
			.vertex_shader = vertexShader.m_GPUShader,
			.fragment_shader = fragmentShader.m_GPUShader,
			.vertex_input_state = SDL_GPUVertexInputState{
				.vertex_buffer_descriptions = m_vertexBufferDescriptions.data(),
				.num_vertex_buffers = static_cast<uint32_t>(m_vertexBufferDescriptions.size()),
				.vertex_attributes = m_vertexAttributes.data(),
				.num_vertex_attributes = static_cast<uint32_t>(m_vertexAttributes.size())
			},
			.primitive_type = m_settings.primitiveType,
			.rasterizer_state = m_settings.rasterizer,
			.depth_stencil_state = m_settings.depthStencil,
			.target_info = SDL_GPUGraphicsPipelineTargetInfo{
				.color_target_descriptions = colorTargetDescriptions.data(),
				.num_color_targets = static_cast<uint32_t>(colorTargetDescriptions.size()),
				.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
				.has_depth_stencil_target = true
			}
		};

		m_GPUPipeline = SDL_CreateGPUGraphicsPipeline(m_GPUDevice, &pipelineCreateInfo);
		if (!m_GPUPipeline) { std::cerr << "ERROR: Pipeline::Create SDL_CreateGPUGraphicsPipeline failed: " << SDL_GetError() << std::endl; }

		return true;
	}

	bool Pipeline::Recreate(const Shader& vertexShader, const Shader& fragmentShader, SDL_Window* window)
	{
		if (m_GPUDevice && m_GPUPipeline) { SDL_ReleaseGPUGraphicsPipeline(m_GPUDevice, m_GPUPipeline); }
		return Create(vertexShader, fragmentShader, m_GPUDevice, window);
	}

	void Pipeline::Read(const rapidjson::Value& value)
	{
		JSON_READ_NAME(value, "depth_test", m_settings.depthStencil.enable_depth_test);
		JSON_READ_NAME(value, "depth_write", m_settings.depthStencil.enable_depth_write);

		// cull mode
		std::string cullMode = "back";
		JSON_READ_NAME(value, "cull_mode", cullMode);

		if (cullMode == "back") m_settings.rasterizer.cull_mode = SDL_GPU_CULLMODE_BACK;
		else if (cullMode == "front") m_settings.rasterizer.cull_mode = SDL_GPU_CULLMODE_FRONT;
		else if (cullMode == "none") m_settings.rasterizer.cull_mode = SDL_GPU_CULLMODE_NONE;

		// fill mode
		std::string fillMode = "fill";
		JSON_READ_NAME(value, "fill_mode", fillMode);

		if (fillMode == "fill") m_settings.rasterizer.fill_mode = SDL_GPU_FILLMODE_FILL;
		else if (fillMode == "line") m_settings.rasterizer.fill_mode = SDL_GPU_FILLMODE_LINE;

		// depth comparison
		std::string depthCompare = "less";
		JSON_READ_NAME(value, "depth_compare", depthCompare);

		if (depthCompare == "less") m_settings.depthStencil.compare_op = SDL_GPU_COMPAREOP_LESS;
		else if (depthCompare == "less_equal") m_settings.depthStencil.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
		else if (depthCompare == "always") m_settings.depthStencil.compare_op = SDL_GPU_COMPAREOP_ALWAYS;
	}

	void Pipeline::AddVertexBuffer(uint32_t pitch)
	{
		SDL_GPUVertexBufferDescription description{
			.slot = static_cast<uint32_t>(m_vertexBufferDescriptions.size()),
			.pitch = pitch,
			.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
			.instance_step_rate = 0
		};

		m_vertexBufferDescriptions.push_back(description);
	}

	void Pipeline::AddVertexAttribute(uint32_t location, SDL_GPUVertexElementFormat format, uint32_t offset)
	{
		SDL_GPUVertexAttribute attribute{
			.location = location,
			.buffer_slot = 0,
			.format = format,
			.offset = offset
		};

		m_vertexAttributes.push_back(attribute);
	}
}