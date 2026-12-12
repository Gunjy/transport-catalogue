#include "json_builder.h"

#include <utility>

namespace catalogue {
namespace json {

struct NodeGet {
	Node operator()(std::nullptr_t) {
		return Node();
	}

	Node operator()(const bool value) {
		return Node(value);
	}

	Node operator()(const int value) {
		return Node(value);
	}

	Node operator()(const double value) {
		return Node(value);
	}

	Node operator()(std::string &&value) {
		return Node(value);
	}

	Node operator()(Array &&value) {
		return Node(value);
	}

	Node operator()(Dict &&value) {
		return Node(value);
	}
};

ContextDictKey::ContextDictKey(Builder &builder) :
	builder_(builder) {
}

ContextDictValue ContextDictKey::Key(std::string key) {
	return builder_.Key(key);
}

Builder & ContextDictKey::EndDict() {
	return builder_.EndDict();
}

ContextDictValue::ContextDictValue(Builder &builder) :
	builder_(builder) {
}

ContextDictKey ContextDictValue::Value(Node::Value value) {
	builder_.ValueForDict(value);
	return {builder_};
}

ContextDictKey ContextDictValue::StartDict() {
	return builder_.StartDict();
}

ContextArray ContextDictValue::StartArray() {
	return builder_.StartArray();
}

ContextArray::ContextArray(Builder &builder) :
	builder_(builder) {
}

ContextArray ContextArray::Value(Node::Value value) {
	builder_.ValueForArray(value);
	return {builder_};
}

ContextDictKey ContextArray::StartDict() {
	return builder_.StartDict();
}

ContextArray ContextArray::StartArray() {
	return builder_.StartArray();
}

Builder & ContextArray::EndArray() {
	return builder_.EndArray();
}

void Builder::CompleteDict() {
	switch (states_.top()) {
		case BuilderState::EMPTY:
			complete_node_ = std::move(dicts_.top());
			dicts_.pop();
			states_.push(BuilderState::BUILD);

			break;
		case BuilderState::DICT_VALUE:
		{
			Dict dict = std::move(dicts_.top());
			dicts_.pop();
			dicts_.top().at(dicts_keys_.top()) = std::move(dict);
			dicts_keys_.pop();
			states_.top() = BuilderState::DICT_KEY;
		}

			break;
		case BuilderState::ARRAY:
			arrays_.top().push_back(std::move(dicts_.top()));
			dicts_.pop();

			break;
		default:
			break;
	}
}

void Builder::CompleteArray() {
	switch (states_.top()) {
		case BuilderState::EMPTY:
			complete_node_ = std::move(arrays_.top());
			arrays_.pop();
			states_.push(BuilderState::BUILD);

			break;
		case BuilderState::ARRAY:
		{
			Array array = std::move(arrays_.top());
			arrays_.pop();
			arrays_.top().push_back(std::move(array));
		}

			break;
		case BuilderState::DICT_VALUE:
			dicts_.top().at(dicts_keys_.top()) = std::move(arrays_.top());
			arrays_.pop();
			dicts_keys_.pop();
			states_.top() = BuilderState::DICT_KEY;

			break;
		default:
			break;
	}
}

void Builder::ValueForDict(Node::Value &value) {
	dicts_.top().at(dicts_keys_.top()) = std::visit(NodeGet{}, std::move(value));
	dicts_keys_.pop();
	states_.top() = BuilderState::DICT_KEY;
}

void Builder::ValueForArray(Node::Value &value) {
	arrays_.top().push_back(std::visit(NodeGet{}, std::move(value)));
}

Builder::Builder() {
	states_.push(BuilderState::EMPTY);
}

ContextDictValue Builder::Key(std::string key) {
	switch (states_.top()) {
		case BuilderState::EMPTY:
			throw std::logic_error("The Dict is not start");
			break;
		case BuilderState::DICT_KEY:
			dicts_.top()[key] = {};
			dicts_keys_.push(std::move(key));
			states_.top() = BuilderState::DICT_VALUE;

			break;
		case BuilderState::DICT_VALUE:
		{
			std::string err{"No value added to key \""};
			err.append(dicts_keys_.top());
			err.append("\"");

			throw std::logic_error(err);
		}

			break;
		case BuilderState::ARRAY:
			throw std::logic_error("The Array is not start");
			break;
		case BuilderState::BUILD:
			throw std::logic_error("Adding to complete node");
			break;
	}

	return {*this};
}

Builder & Builder::Value(Node::Value value) {
	switch (states_.top()) {
		case BuilderState::EMPTY:
			complete_node_ = std::visit(NodeGet{}, std::move(value));
			states_.push(BuilderState::BUILD);

			break;
		case BuilderState::DICT_KEY:
			throw std::logic_error("The value key is not specified");
			break;
		case BuilderState::DICT_VALUE:
			ValueForDict(value);

			break;
		case BuilderState::ARRAY:
			ValueForArray(value);

			break;
		case BuilderState::BUILD:
			throw std::logic_error("Adding to complete node");
			break;
	}

	return *this;
}

ContextDictKey Builder::StartDict() {
	switch (states_.top()) {
		case BuilderState::EMPTY:
		case BuilderState::ARRAY:
		case BuilderState::DICT_VALUE:
			dicts_.push({});
			states_.push(BuilderState::DICT_KEY);

			break;
		case BuilderState::DICT_KEY:
			throw std::logic_error("The Dict is not end");
			break;
		case BuilderState::BUILD:
			throw std::logic_error("Adding to complete node");
			break;
	}

	return {*this};
}

Builder & Builder::EndDict() {
	switch (states_.top()) {
		case BuilderState::EMPTY:
			throw std::logic_error("The Dict is not start");
			break;
		case BuilderState::DICT_KEY:
			states_.pop();
			CompleteDict();

			break;
		case BuilderState::DICT_VALUE:
		{
			std::string err{"No value added to key \""};
			err.append(dicts_keys_.top());
			err.append("\"");

			throw std::logic_error(err);
		}

			break;
		case BuilderState::ARRAY:
			throw std::logic_error("The Array is not end");
			break;
		case BuilderState::BUILD:
			throw std::logic_error("Adding to complete node");
			break;
	}

	return *this;
}

ContextArray Builder::StartArray() {
	switch (states_.top()) {
		case BuilderState::EMPTY:
		case BuilderState::ARRAY:
		case BuilderState::DICT_VALUE:
			arrays_.push({});
			states_.push(BuilderState::ARRAY);

			break;
		case BuilderState::DICT_KEY:
			throw std::logic_error("The Dict is not end");
			break;
		case BuilderState::BUILD:
			throw std::logic_error("Adding to complete node");
			break;
	}

	return {*this};
}

Builder & Builder::EndArray() {
	switch (states_.top()) {
		case BuilderState::EMPTY:
			throw std::logic_error("The Array is not start");
			break;
		case BuilderState::DICT_KEY:
		case BuilderState::DICT_VALUE:
			throw std::logic_error("The Dict is not end");
			break;
		case BuilderState::ARRAY:
			states_.pop();
			CompleteArray();

			break;
		case BuilderState::BUILD:
			throw std::logic_error("Adding to complete node");
			break;
	}

	return *this;
}

Node Builder::Build() {
	if (states_.top() != BuilderState::BUILD) {
		throw std::logic_error("Building incomplete node");
	}

	return complete_node_;
}

}
}
