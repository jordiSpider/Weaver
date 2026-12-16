
#pragma once
#include <cstdio>
#include <filesystem>
#include <string>
#include <unordered_map>

#include <fmt/format.h>


/**
 * @file StorageBridge.h
 * @brief Serialized disk output for text blocks formatted by worker threads.
 */

/**
 * @namespace StorageBridge
 * @ingroup weaver_parallelization
 * @brief Appends preformatted text blocks to files through shared open streams.
 *
 * Worker threads format text into their own `fmt::memory_buffer` and the
 * thread that ran the loop submits the buffers here once the loop has ended.
 * The bridge is **not thread-safe**: its stream map and unlocked writes have no
 * mutex, so calls must never run concurrently, even for different paths.
 *
 * @verbatim embed:rst:leading-asterisk
 * See :ref:`parallelization-guide` for the writing workflow.
 * @endverbatim
 */
namespace StorageBridge {
	/** @brief When true, submitted buffers are discarded and no file is opened or written. */
	inline bool diskOutputMockEnabled = false;

	/** @brief Streams currently open, keyed by path string. Not protected by a mutex. */
	inline std::unordered_map<std::string, std::FILE*> openFiles;

	/**
	 * @brief Enables or disables the disk-output mock mode.
	 * @param enabled True to discard all output sent through the bridge.
	 */
	inline void setDiskOutputMockEnabled(bool enabled) {
		diskOutputMockEnabled = enabled;
	}


	/**
	 * @brief Opens a file for appending (if needed) and writes its header line.
	 * @param filePath Destination file.
	 * @param header Header text; a newline is added after it. The header is written
	 *        only when this call opens the file.
	 */
	void writeHeaderPackToDisk(const std::filesystem::path& filePath, const std::string& header);

	/**
	 * @brief Appends a formatted block to a file and empties the buffer.
	 * @param filePath Destination file, opened if it is not already open.
	 * @param formattedTextBlock Text to write; cleared after the call so it can be reused.
	 */
	void writeContentPackToDisk(const std::filesystem::path& filePath, fmt::memory_buffer& formattedTextBlock);

	/**
	 * @brief Closes a file previously opened through the bridge.
	 * @param filePath File to close.
	 */
	void writeClosePackToDisk(const std::filesystem::path& filePath);

	/**
	 * @brief Writes header and content to a file and closes it.
	 * @param filePath Destination file.
	 * @param header Header text written when the file is opened by this call.
	 * @param formattedTextBlock Text to write; cleared after the call.
	 */
	void writeFullFilePackToDisk(const std::filesystem::path& filePath, const std::string& header, fmt::memory_buffer& formattedTextBlock);

	/**
	 * @brief Common implementation of the write functions.
	 *
	 * Does nothing but clear the buffer in mock mode. Otherwise it opens the file
	 * in append-binary mode with a 64 KiB stream buffer if needed, writes the
	 * header on opening, writes and clears the block, and optionally closes the
	 * file. A failure to open the file is reported through `LogManager` and the
	 * block is not written.
	 *
	 * @param filePath Destination file.
	 * @param header Header written only when the file is opened by this call; may be empty.
	 * @param closeAfterWrite True to close the file after writing.
	 * @param formattedTextBlock Text to write; cleared after the call.
	 */
	void writePackToDisk(
		const std::filesystem::path& filePath, const std::string& header, 
		bool closeAfterWrite, fmt::memory_buffer& formattedTextBlock
	);
}
