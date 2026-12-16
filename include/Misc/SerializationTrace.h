#pragma once

#include <cstdint>
#include <ostream>
#include <stdexcept>

namespace SerializationTrace {

struct State {
	std::ostream* traceStream;
	std::ostream* archiveStream;
	std::uint64_t fieldIndex = 0;
};

inline thread_local State* activeState = nullptr;

inline std::streamoff streamPosition(std::ostream& stream) {
	const std::streampos position = stream.tellp();
	return position == std::streampos(-1) ? -1 : static_cast<std::streamoff>(position);
}

class Scope {
public:
	Scope(std::ostream& traceStream, std::ostream& archiveStream)
		: previousState(activeState), state{ &traceStream, &archiveStream } {
		activeState = &state;
		traceStream << "index\tstart\tend\tsource\tline\tfield\n";
	}

	Scope(const Scope&) = delete;
	Scope& operator=(const Scope&) = delete;

	~Scope() {
		if (activeState == &state) {
			activeState = previousState;
		}
	}

	void finish() {
		if (activeState == &state) {
			activeState = previousState;
		}
		state.traceStream->flush();
		if (!*state.traceStream) {
			throw std::runtime_error("Failed to write serialization trace.");
		}
	}

private:
	State* previousState;
	State state;
};

template <class Archive, class Value>
void serializeField(Archive& archive, Value&& value, const char* field, const char* source, int line) {
	State* const state = activeState;
	const std::streamoff start = state == nullptr ? -1 : streamPosition(*state->archiveStream);
	archive & value;
	if (state != nullptr) {
		const std::streamoff end = streamPosition(*state->archiveStream);
		*state->traceStream << state->fieldIndex++ << '\t' << start << '\t' << end << '\t'
			<< source << '\t' << line << '\t' << field << '\n';
	}
}

}

#define WEAVER_SERIALIZE_FIELD(archive, field) \
	::SerializationTrace::serializeField((archive), (field), #field, __FILE__, __LINE__)
