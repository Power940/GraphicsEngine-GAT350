#pragma once
#include <Core/Singleton.h>
#include "Resource.h"
#include <concepts>
#include <iostream>
#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <utility>


namespace STR_FALL
{
	class ResourceManager : public Singleton<ResourceManager>
	{
	public:
		inline static ResourceManager& ResManager() { return ResourceManager::Instance(); }
		void Clear() { m_resources.clear(); }
		inline const std::map<std::string, res_t<>>& GetAllResources() const { return m_resources; }

		template <typename T, typename ... Args>
		requires std::derived_from<T, Resource>
		res_t<T> Get(const std::string& name, Args&& ... args);

		template <typename T, typename ... Args>
		requires std::derived_from<T, Resource>
		res_t<T> GetWithID(const std::string& id, const std::string& name, Args && ...args);

		bool AddRes(const std::string& id, const res_t<Resource>& resource)
		{
			if (m_resources.contains(id))
			{
				std::cerr << "Resource id is already in map" << std::endl;
				return false;
			}

			m_resources[id] = resource;
			return true;
		}

		template<typename T>
		requires std::derived_from<T, Resource>
		std::vector<T*> GetAllOfType();

	private:
		std::map<std::string, res_t<>> m_resources;
	};


	template<typename T, typename ... Args>
	requires std::derived_from<T, Resource>
	inline res_t<T> ResourceManager::Get(const std::string& name, Args&& ... args)
	{
		auto iter = m_resources.find(name);
		if (iter != m_resources.end())
		{
			auto& base = iter->second;
			auto resource = std::dynamic_pointer_cast<T>(base);

			return resource;
		}
		return GetWithID<T>(name, name, std::forward<Args>(args)...);
	}


	template<typename T, typename ...Args>
	requires std::derived_from<T, Resource>
	inline res_t<T> ResourceManager::GetWithID(const std::string& id, const std::string& name, Args&& ...args)
	{
		auto iter = m_resources.find(id);
		if (iter != m_resources.end())
		{
			auto& base = iter->second;
			auto resource = std::dynamic_pointer_cast<T>(base);

			if (resource == nullptr)
			{
				std::cerr << "Resource type mismatch: " << id << std::endl;
				return res_t<T>();
			}

			return resource;
		}

		res_t<T> resource = std::make_shared<T>();

		if (!resource->Load(name, std::forward<Args>(args)...))
		{
			std::cerr << "Could not load resource: " << name << std::endl;
			return res_t<T>();
		}

		m_resources[id] = resource;

		return resource;
	}


	template<typename T>
	requires std::derived_from<T, Resource>
	inline std::vector<T*> ResourceManager::GetAllOfType()
	{
		std::vector<T*> validResources;

		for (auto& res : m_resources)
		{
			if (dynamic_cast<T*>(res.second.get()))
			{
				validResources.push_back(dynamic_cast<T*>(res.second.get()));
			}
		}

		return validResources;
	}
}