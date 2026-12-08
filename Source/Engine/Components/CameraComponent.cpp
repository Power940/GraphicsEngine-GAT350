#include "pch.h"
#include "CameraComponent.h"
#include "Core/Factory.h"
#include "StarFallEngine.h"

namespace STR_FALL
{
	FACTORY_REG(CameraComponent)

	void CameraComponent::Read(const rapidjson::Value& value)
	{
		Component::Read(value);

		JSON_READ(value, m_fov);
		JSON_READ(value, m_nearPlane);
		JSON_READ(value, m_farPlane);
		JSON_READ(value, m_aspect);

		if (m_aspect == 0.0f)
		{
			m_aspect = STR_Engine::Get().m_renderer.GetAspect();
		}
	}

	void CameraComponent::Update(float dt)
	{
		m_view = glm::lookAtRH(m_owner->GetTransform().m_pos, m_owner->GetTransform().m_pos + m_owner->GetTransform().Forward(), m_owner->GetTransform().Up());
		if (m_projectionTpye == ProjectionType::Perspective)
		{
			m_projection = glm::perspectiveRH_ZO(glm::radians(m_fov), m_aspect, m_nearPlane, m_farPlane);
		}
		else if (m_projectionTpye == ProjectionType::Orthographic)
		{
			float halfHeight = m_size * 0.5f;
			float halfWidth = halfHeight * m_aspect;

			m_projection = glm::orthoRH_ZO(-halfWidth, halfWidth, -halfHeight, halfHeight, m_nearPlane, m_farPlane);
		}
	}

	void CameraComponent::UpdateGui()
	{
		ImGui::Combo("Projection", (int*)(&m_projectionTpye), "Perspective\0Orthographic\0");
		if (m_projectionTpye == ProjectionType::Perspective)
		{
			ImGui::DragFloat("FOV", &m_fov, 0.1f);
		}
		else if (m_projectionTpye == ProjectionType::Orthographic)
		{
			ImGui::DragFloat("size", &m_size, 0.1f);
		}
		ImGui::DragFloat("near plane", &m_nearPlane, 0.1f);
		ImGui::DragFloat("far plane", &m_farPlane, 0.1f);
		ImGui::DragFloat("aspect ratio", &m_aspect, 0.1f);
	}
}