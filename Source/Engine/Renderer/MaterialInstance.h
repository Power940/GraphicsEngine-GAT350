#pragma once
#include "Resources/Resource.h"
#include "Material.h"
#include "Texture.h"

namespace STR_FALL
{
	class Texture;

	class MaterialInstance : public Resource
	{
	public:
		MaterialInstance() = default;
		explicit MaterialInstance(const res_t<Material> material);

		void Initialize(const res_t<Material>& material);
		bool Load(const std::string& filename, const class Renderer& renderer);

		void Bind(SDL_GPUCommandBuffer* commandBuffer, SDL_GPURenderPass* renderPass) const;

		void SetTexture(size_t slot, res_t<Texture> texture);
		bool SetTexture(const std::string& name, res_t<Texture> texture);

		MaterialData& GetData() { return m_data; }
		const MaterialData& GetData() const { return m_data; }
		const Material& GetMaterial() const { return *m_material; }

		std::string m_materialName = "";

		void UpdateGui() override
		{
			ImGui::Text("Material Name: %s", m_materialName.c_str());

			ImGui::ColorEdit4("Base Color", glm::value_ptr(m_data.baseColor));
			ImGui::ColorEdit3("Specular Color", glm::value_ptr(m_data.specularColor));
			ImGui::ColorEdit3("Emissive Color", glm::value_ptr(m_data.emissiveColor));
			ImGui::SliderFloat("Shininess", &m_data.shininess, 0, 256);
			ImGui::SliderFloat("Normal Strength", &m_data.normalStrength, 0, 50);
			ImGui::DragFloat2("Tiling", glm::value_ptr(m_data.tiling), 0.1f);
			ImGui::DragFloat2("Offset", glm::value_ptr(m_data.offset), 0.1f);

			ImGui::DragFloat("fParams [0] (IOR)", &m_data.fParams[0], 1.0f, 3.0f);
			ImGui::DragFloat("fParams [1]", &m_data.fParams[1], 0.1f);
			ImGui::DragFloat("fParams [2]", &m_data.fParams[2], 0.1f);
			ImGui::DragFloat("fParams [3]", &m_data.fParams[3], 0.1f);

			ImGui::DragScalar("iParams [0] (Post processing flags)", ImGuiDataType_U32, &m_data.iParams[0]);
			ImGui::DragScalar("iParams [1]", ImGuiDataType_U32, &m_data.iParams[1]);
			ImGui::DragScalar("iParams [2]", ImGuiDataType_U32, &m_data.iParams[2]);
			ImGui::DragScalar("iParams [3]", ImGuiDataType_U32, &m_data.iParams[3]);

			if (m_material->GeMaterialType() == MaterialType::PostProcess)
			{
				ImGui::CheckboxFlags("Grayscale", &m_data.iParams[0], (uint32_t)PostProcess::GRAYSCALE);
				ImGui::SameLine();
				ImGui::CheckboxFlags("Invert", &m_data.iParams[0], (uint32_t)PostProcess::INVERT);
				ImGui::SameLine();
				ImGui::CheckboxFlags("Tint", &m_data.iParams[0], (uint32_t)PostProcess::TINT);
				ImGui::CheckboxFlags("Grain", &m_data.iParams[0], (uint32_t)PostProcess::GRAIN);
				ImGui::SameLine();
				ImGui::CheckboxFlags("Scanline", &m_data.iParams[0], (uint32_t)PostProcess::SCANLINE);
				ImGui::SameLine();
				ImGui::CheckboxFlags("Vignette", &m_data.iParams[0], (uint32_t)PostProcess::VIGNETTE);
				ImGui::CheckboxFlags("Posterize", &m_data.iParams[0], (uint32_t)PostProcess::POSTERIZE);
				ImGui::SameLine();
				ImGui::CheckboxFlags("Pixelate", &m_data.iParams[0], (uint32_t)PostProcess::PIXELATE);
				ImGui::SameLine();
				ImGui::CheckboxFlags("Wave", &m_data.iParams[0], (uint32_t)PostProcess::WAVE);
			}

			for (auto& Texture : m_textures)
			{
				if (Texture) { Texture->UpdateGui(); }
			}
		}

	private:
		res_t<Material> m_material;
		MaterialData m_data;
		std::vector<res_t<Texture>> m_textures;
	};
}