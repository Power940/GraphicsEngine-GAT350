#pragma once
#include "Resources/Resource.h"
#include "Shader.h"
#include "Pipeline.h"
#include <glm/glm.hpp>
#include "Texture.h"

namespace STR_FALL
{
	enum class PostProcess { GRAYSCALE = 1, INVERT = 2, TINT = 4, GRAIN = 8, SCANLINE = 16, VIGNETTE = 32, POSTERIZE = 64, PIXELATE = 128, WAVE = 256 };

	enum class MaterialType
	{
		Lit,
		Unlit,
		PostProcess,
		Skybox,
		Reflection,
		Refraction
	};

	struct MaterialData
	{
		glm::vec4 baseColor = glm::vec4(1.0f);

		glm::vec3 specularColor = glm::vec3(1.0f);
		float shininess = 32.0f;

		glm::vec3 emissiveColor = glm::vec3(0.0f);
		float normalStrength = 1.0f;

		glm::vec2 tiling = glm::vec2(1.0f);
		glm::vec2 offset = glm::vec2(0.0f);

		glm::vec4 fParams = glm::vec4(1);
		glm::uvec4 iParams = glm::vec4(0);
	};

	class Material : public Resource
	{
	public:
		bool Load(const std::string& filename, const class Renderer& renderer);

		const MaterialData& GetDefaults() const { return m_defaults; }

		size_t GetTextureSlotCount() const { return m_textureSlots.size(); }
		int GetTextureSlot(const std::string& name) const;

		const Pipeline& GetPipeline() const { return m_pipeline; }
		const std::vector<res_t<Texture>>& GetDefaultTextures() const { return m_defaultTextures; }
		const res_t<Texture>& GetDefaultTextureAt(size_t slot) const { return m_defaultTextures.at(slot); }

		MaterialType GeMaterialType() const { return m_materialType; }

		bool RecreatePipeline(SDL_Window* window);

		void UpdateGui()
		{
			if (ImGui::CollapsingHeader("Vertex Shader", ImGuiTreeNodeFlags_CollapsingHeader))
			{
				m_vertexShader->UpdateGui();
			}

			if (ImGui::CollapsingHeader("Fragment Shader", ImGuiTreeNodeFlags_CollapsingHeader))
			{
				m_fragmentShader->UpdateGui();
			}

			if (ImGui::CollapsingHeader("Pipeline", ImGuiTreeNodeFlags_CollapsingHeader))
			{
				m_pipeline.UpdateGui();
			}

			if (ImGui::CollapsingHeader("Texture Slots", ImGuiTreeNodeFlags_CollapsingHeader))
			{
				for (std::string& textureSlot : m_textureSlots)
				{
					ImGui::Text(textureSlot.c_str());
				}
			}
		}

	private:
		res_t<Shader> m_vertexShader;
		res_t<Shader> m_fragmentShader;
		Pipeline m_pipeline;

		MaterialData m_defaults;
		std::vector<std::string> m_textureSlots;
		std::vector<res_t<Texture>> m_defaultTextures;
		MaterialType m_materialType = MaterialType::Lit;
	};
}