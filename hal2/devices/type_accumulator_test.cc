#include "hal2/devices/type_accumulator.h"

#include <type_traits>
#include <utility>

#include "gtest/gtest.h"

namespace tvsc::hal2::devices {

struct A final {
  int value = 1;
};
struct B final {
  int value = 2;
};
struct C final {
  int value = 3;
};
struct D final {
  int value = 4;
};
struct E final {
  int value = 5;
};

template <typename... Ts>
struct TypeHolder final {};

template <typename T>
struct IsBOrC final {
  static constexpr bool value{std::is_same_v<T, B> or std::is_same_v<T, C>};
};

template <typename T>
struct AlwaysFalse final : std::false_type {};

template <typename T>
struct AlwaysTrue final : std::true_type {};

template <typename Accumulator, typename Type>
struct OnlyIfNotTooLarge final {
  static constexpr bool value = (Accumulator::size < 5);
};

TEST(TypeAccumulatorTest, InitialAccumulatorHasNoTypes) {
  using Accumulator = TypeAccumulator<>;

  static_assert(Accumulator::size == 0);
  static_assert(not Accumulator::contains<A>);
  static_assert(not Accumulator::contains<B>);
}

TEST(TypeAccumulatorTest, OneTypeAddedHasOneType) {
  using Accumulator = TypeAccumulator<>::Append<A>;

  static_assert(Accumulator::size == 1);
  static_assert(Accumulator::contains<A>);
  static_assert(not Accumulator::contains<B>);
}

TEST(TypeAccumulatorTest, SeveralTypesAddedHasThoseTypes) {
  using Accumulator = TypeAccumulator<>::Append<A>::Append<B>::Append<C>::Append<D>;

  static_assert(Accumulator::size == 4);
  static_assert(Accumulator::contains<A>);
  static_assert(Accumulator::contains<B>);
  static_assert(Accumulator::contains<C>);
  static_assert(Accumulator::contains<D>);
  static_assert(not Accumulator::contains<E>);
}

TEST(TypeAccumulatorTest, AppendUniqueSkipsExistingAndAppendsNew) {
  using Accumulator = TypeAccumulator<A, B>::AppendUnique<B>::AppendUnique<C>;

  static_assert(std::is_same_v<Accumulator, TypeAccumulator<A, B, C>>);
}

TEST(TypeAccumulatorTest, AppendIfAppendsWhenHasMatchIsTrueAndSkipsWhenFalse) {
  using Matched = TypeAccumulator<A, B>::AppendIf<IsBOrC, D>;
  using Unmatched = TypeAccumulator<A, D>::AppendIf<IsBOrC, E>;

  static_assert(std::is_same_v<Matched, TypeAccumulator<A, B, D>>);
  static_assert(std::is_same_v<Unmatched, TypeAccumulator<A, D>>);
}

TEST(TypeAccumulatorTest, ConcatAppendsAllOtherTypesIncludingDuplicates) {
  using EmptyConcat = TypeAccumulator<A>::Concat<>;
  using Combined = TypeAccumulator<A>::Concat<B, B, C>;

  static_assert(std::is_same_v<EmptyConcat, TypeAccumulator<A>>);
  static_assert(std::is_same_v<Combined, TypeAccumulator<A, B, B, C>>);
}

TEST(TypeAccumulatorTest, ConcatUniqueDeduplicatesAgainstExistingAndWithinOtherTypes) {
  using EmptyOther = TypeAccumulator<A, B>::ConcatUnique<>;
  using Merged = TypeAccumulator<A, B>::ConcatUnique<B, C, C, D, A, E, E>;
  using NonUniqueInitial = TypeAccumulator<A, B, A>::ConcatUnique<B, C, C, D, A, E, E>;

  static_assert(std::is_same_v<EmptyOther, TypeAccumulator<A, B>>);
  static_assert(std::is_same_v<Merged, TypeAccumulator<A, B, C, D, E>>);
  static_assert(std::is_same_v<NonUniqueInitial, TypeAccumulator<A, B, A, C, D, E>>);
}

TEST(TypeAccumulatorTest, ConcatIfFiltersUsingCurrentAccumulatorState) {
  using Filtered = TypeAccumulator<A>::ConcatIf<OnlyIfNotTooLarge, B, B, A, C, D, E>;

  static_assert(std::is_same_v<Filtered, TypeAccumulator<A, B, B, A, C>>);
}

TEST(TypeAccumulatorTest, HasMatchEvaluatesPredicatesAcrossTypes) {
  static_assert(TypeAccumulator<A, B, C>::has_match<IsBOrC>);
  static_assert(not TypeAccumulator<A, D, E>::has_match<IsBOrC>);
  static_assert(not TypeAccumulator<>::has_match<AlwaysTrue>);
}

TEST(TypeAccumulatorTest, MatchSelectsFirstMatchingType) {
  using FirstMatch = TypeAccumulator<A, C, B, D>::Match<IsBOrC>;

  static_assert(std::is_same_v<FirstMatch, C>);
}

TEST(TypeAccumulatorTest, ForEachInvokesCallableForEachTypeInOrder) {
  constexpr auto empty_tuple =
      TypeAccumulator<>::for_each([]<typename T>() constexpr { return T{}.value; });
  static_assert(std::tuple_size_v<decltype(empty_tuple)> == 0);

  constexpr auto values =
      TypeAccumulator<A, C, E>::for_each([]<typename T>() constexpr { return T{}.value; });
  static_assert(std::get<0>(values) == 1);
  static_assert(std::get<1>(values) == 3);
  static_assert(std::get<2>(values) == 5);
}

TEST(TypeAccumulatorTest, CanInstantiateTemplateParameterPackType) {
  using Accumulator = TypeAccumulator<A, B>::Append<C>;
  using Instantiated = Accumulator::Instantiate<TypeHolder>;

  static_assert(std::is_same_v<Instantiated, TypeHolder<A, B, C>>);
}

TEST(TypeAccumulatorTest, CanInstantiateTemplateParameterPackTypeWithOnePrefix) {
  using Accumulator = TypeAccumulator<B>::Append<C>;
  using Instantiated = Accumulator::InstantiateWithPrefix<TypeHolder, A>;

  static_assert(std::is_same_v<Instantiated, TypeHolder<A, B, C>>);
}

TEST(TypeAccumulatorTest, CanInstantiateTemplateParameterPackTypeWithMultiplePrefixes) {
  using Accumulator = TypeAccumulator<D, E>;
  using Instantiated = Accumulator::InstantiateWithPrefix<TypeHolder, A, B, C>;

  static_assert(std::is_same_v<Instantiated, TypeHolder<A, B, C, D, E>>);
}

}  // namespace tvsc::hal2::devices
