#pragma once

#include <string>
#include "json.hpp"

namespace ChoiceGroups
{
	using json = nlohmann::json;
	constexpr const char* marker = "_dialogueEditorChoiceGroup";

	inline void encodeNode(json& node, bool isChoice)
	{
		if (node.contains("texts") && node["texts"].is_array())
			for (auto& text : node["texts"])
				encodeNode(text, false);
		if (node.contains("choices") && node["choices"].is_array())
			for (auto& choice : node["choices"])
				encodeNode(choice, true);

		if (!isChoice || !node.contains("choices") || !node["choices"].is_array() || node["choices"].empty())
			return;

		if (!node.contains("texts"))
			node["texts"] = json::array();

		std::string id = "DIALOGUE_EDITOR_CHOICE_GROUP";
		int suffix = 0;
		auto idExists = [&](const std::string& candidate) {
			for (const auto& text : node["texts"])
				if (text.value("id", "") == candidate) return true;
			return false;
		};
		while (idExists(id))
			id = "DIALOGUE_EDITOR_CHOICE_GROUP_" + std::to_string(++suffix);

		// The game reads choices from text entries, not directly from choices.
		json group = {
			{"id", id}, {"portrait", "none"}, {"text", ""},
			{marker, true}, {"choices", std::move(node["choices"])}
		};
		node.erase("choices");
		node["texts"].push_back(std::move(group));
	}

	inline void decodeNode(json& node, bool isChoice)
	{
		if (node.contains("texts") && node["texts"].is_array())
			for (auto& text : node["texts"])
				decodeNode(text, false);
		if (node.contains("choices") && node["choices"].is_array())
			for (auto& choice : node["choices"])
				decodeNode(choice, true);

		if (!isChoice || node.contains("choices") || !node.contains("texts") ||
			!node["texts"].is_array() || node["texts"].empty())
			return;

		auto& group = node["texts"].back();
		if (!group.is_object() || group.size() != 5 || !group.contains("id") ||
			!group["id"].is_string() || group.value("portrait", "") != "none" ||
			group.value("text", "not empty") != "" || !group.contains(marker) ||
			group[marker] != true || !group.contains("choices") || !group["choices"].is_array())
			return;

		json choices = std::move(group["choices"]);
		node["texts"].erase(node["texts"].end() - 1);
		node["choices"] = std::move(choices);
	}

	inline void encode(json& root)
	{
		if (root.contains("dialogues") && root["dialogues"].is_array())
			for (auto& dialogue : root["dialogues"])
				encodeNode(dialogue, false);
	}

	inline void decode(json& root)
	{
		if (root.contains("dialogues") && root["dialogues"].is_array())
			for (auto& dialogue : root["dialogues"])
				decodeNode(dialogue, false);
	}
}
