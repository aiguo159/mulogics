#include "mul/base/obj/countable.hpp"

#include <cstdint>
#include <type_traits>

#include "mul/base/unit.h"

using namespace mul;

namespace {

struct Counted : public ClsCountable<Counted> {};
struct OtherCounted : public ClsCountable<OtherCounted, unsigned> {};
struct NamedA : public NamedCountable<"group-a"> {};
struct NamedB : public NamedCountable<"group-b"> {};

}  // namespace

static_assert(std::is_same_v<Counted::Counter_t, uint64_t>);
static_assert(std::is_same_v<OtherCounted::Counter_t, unsigned>);
static_assert(std::is_same_v<NamedA::Counter_t, uint64_t>);

TEST_FN(Countable, ops, eMulUtContinueOnFail, {
	TEST_EQ(Counted::inst_cnt(), 0u);
	{
		Counted a;
		Counted b;
		OtherCounted c;
		TEST_EQ(Counted::inst_cnt(), 2u);
		TEST_EQ(OtherCounted::inst_cnt(), 1u);
	}
	TEST_EQ(Counted::inst_cnt(), 0u);
	TEST_EQ(OtherCounted::inst_cnt(), 0u);

	{
		NamedA a;
		NamedA b;
		NamedB c;
		TEST_EQ(NamedA::inst_cnt(), 2u);
		TEST_EQ(NamedB::inst_cnt(), 1u);
	}
	TEST_EQ(NamedA::inst_cnt(), 0u);
	TEST_EQ(NamedB::inst_cnt(), 0u);
})
