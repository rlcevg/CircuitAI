/*
 * MaskHandler.h
 *
 *  Created on: Apr 7, 2019
 *      Author: rlcevg
 */

#ifndef SRC_CIRCUIT_UTIL_MASKHANDLER_H_
#define SRC_CIRCUIT_UTIL_MASKHANDLER_H_

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>

namespace circuit {

// Assigns names to numeric type IDs and one-bit masks. Callers combine masks
// with bitwise OR to represent several roles, sides or attributes at once.
// Registration is lazy: looking up a new nonempty name allocates the next ID.
class CMaskHandler final {
public:
	using Type = int;
	using Mask = uint64_t;
	struct TypeMask {
		TypeMask() : TypeMask(-1, 0) {}
		TypeMask(Type t, Mask m) : type(t), mask(m) {}
		TypeMask(const TypeMask& o) : TypeMask(o.type, o.mask) {}
		Type type;
		Mask mask;
	};
	using MaskName = std::unordered_map<std::string, TypeMask>;

	CMaskHandler(const CMaskHandler&) = delete;
	CMaskHandler& operator=(const CMaskHandler&) = delete;
	CMaskHandler();
	~CMaskHandler();

	// masks work as bitfields, so
	// we can not support more than this
	static constexpr inline int GetMaxMasks() { return (sizeof(Mask) * 8); }

	void Init();
	void Release();

	bool HasType(const std::string& name) const { return masks.find(name) != masks.end(); }
	Type GetType(const std::string& name) { return GetTypeMask(name).type; }

	Mask GetMask(const std::string& name) { return GetTypeMask(name).mask; }

	// This shifts a signed int before conversion to Mask. Large or negative
	// type values can invoke undefined behavior; the 64-bit Mask return type
	// alone does not make all 64 shifts safe.
	static Mask GetMask(Type type) { return (1 << type); }

	std::string GetName(Type type) const;

	// Return the existing type and mask, or allocate the next type for a new
	// name. Empty names or exhausted slots return type -1 and mask 0.
	TypeMask GetTypeMask(const std::string& name);

	/**
	 * ORs the masks for space-separated names, allocating unknown names.
	 * @see GetMask(std::string name)
	 */
	Mask GetMasks(const std::string& names);

	/**
	 * Return registered names whose masks match set bits within the width of
	 * unsigned int. The scan skips higher bits.
	 * @see GetMask(std::string name)
	 */
	std::vector<std::string> GetMaskNames(Mask bits) const;

	const MaskName& GetMasks() const { return masks; }

private:
	// Init reserves the full registration limit to avoid rehashing as names
	// are added. Keep the table unchanged while GetMaskNames iterates it.
	MaskName masks;

	Type firstUnused = 0;
};

using SideType = CMaskHandler::Type;

} // namespace circuit

#endif // SRC_CIRCUIT_UTIL_MASKHANDLER_H_
