#pragma once

#include <stack>

#include "json.h"

namespace catalogue {
namespace json {

class Builder;
class ContextDictValue;
class ContextArray;

enum class BuilderState {
	EMPTY,
	DICT_KEY,
	DICT_VALUE,
	ARRAY,
	BUILD
};

class ContextDictKey {
public:
	ContextDictKey(Builder &builder);
	ContextDictValue Key(std::string key);
	Builder & EndDict();
private:
	Builder &builder_;
};

class ContextDictValue {
public:
	ContextDictValue(Builder &builder);
	ContextDictKey Value(Node::Value value);
	ContextDictKey StartDict();
	ContextArray StartArray();
private:
	Builder &builder_;
};

class ContextArray {
public:
	ContextArray(Builder &builder);
	ContextArray Value(Node::Value value);
	ContextDictKey StartDict();
	ContextArray StartArray();
	Builder & EndArray();
private:
	Builder &builder_;
};

class Builder {
public:
	friend ContextDictValue;
	friend ContextArray;

	Builder();
	ContextDictValue Key(std::string key);
	Builder & Value(Node::Value value);
	ContextDictKey StartDict();
	Builder & EndDict();
	ContextArray StartArray();
	Builder & EndArray();

	Node Build();

private:
	std::stack<BuilderState> states_;
	Node complete_node_;
	std::stack<std::string> dicts_keys_;
	std::stack<Dict> dicts_;
	std::stack<Array> arrays_;

	void CompleteDict();
	void CompleteArray();
	void ValueForDict(Node::Value &value);
	void ValueForArray(Node::Value &value);
};

}
}
