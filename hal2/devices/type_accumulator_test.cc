#include "hal2/devices/type_accumulator.h"

#include <type_traits>
#include <utility>

#include "gtest/gtest.h"

namespace tvsc::hal2::devices {

struct A final {
  static constexpr int value = 1;
};
struct B final {
  static constexpr int value = 2;
};
struct C final {
  static constexpr int value = 3;
};
struct D final {
  static constexpr int value = 4;
};
struct E final {
  static constexpr int value = 5;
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

// Mapping functions.
template <auto V>
struct IntConstantTag final {
  using type = std::integral_constant<decltype(V), V>;
};

template <typename T>
struct RotateTag;

template <>
struct RotateTag<A> final {
  using type = B;
};

template <>
struct RotateTag<B> final {
  using type = C;
};

template <>
struct RotateTag<C> final {
  using type = D;
};

template <>
struct RotateTag<D> final {
  using type = E;
};

template <>
struct RotateTag<E> final {
  using type = A;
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
  using Matched = TypeAccumulator<A, B>::AppendIf<IsBOrC, C>;
  using Unmatched = TypeAccumulator<A, D>::AppendIf<IsBOrC, E>;

  static_assert(std::is_same_v<Matched, TypeAccumulator<A, B, C>>);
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

/**
 * has_match should be thought of as false or Predicate<Type 1> or Predicate<Type 2> or ...
 * If there are no types, has_match should just be the identity element of the or operator, which is
 * the false value.
 */
TEST(TypeAccumulatorTest, HasMatchIsFalseForEmptyAccumulator) {
  static_assert(not TypeAccumulator<>::has_match<AlwaysTrue>);
  static_assert(not TypeAccumulator<>::has_match<AlwaysFalse>);
}

TEST(TypeAccumulatorTest, HasMatchEvaluatesPredicatesAcrossTypes) {
  static_assert(TypeAccumulator<A, B, C>::has_match<IsBOrC>);
  static_assert(not TypeAccumulator<A, D, E>::has_match<IsBOrC>);
  static_assert(TypeAccumulator<A>::has_match<AlwaysTrue>);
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

TEST(TypeAccumulatorTest, JoinCombinesTwoAccumulatorsInOrder) {
  using EmptyLhs = TypeAccumulator<>::Join<TypeAccumulator<A, B>>;
  using EmptyRhs = TypeAccumulator<B, A, E>::Join<TypeAccumulator<>>;
  using Combined = TypeAccumulator<A, B>::Join<TypeAccumulator<C, B, D>>;

  static_assert(std::is_same_v<EmptyLhs, TypeAccumulator<A, B>>);
  static_assert(std::is_same_v<EmptyRhs, TypeAccumulator<B, A, E>>);
  static_assert(std::is_same_v<Combined, TypeAccumulator<A, B, C, B, D>>);
}

TEST(TypeAccumulatorTest, JoinUniqueDeduplicatesAgainstLhsAndWithinRhs) {
  using EmptyRhs = TypeAccumulator<A, B>::JoinUnique<TypeAccumulator<>>;
  using Merged = TypeAccumulator<A, B>::JoinUnique<TypeAccumulator<B, C, C, D, A, E, E>>;

  static_assert(std::is_same_v<EmptyRhs, TypeAccumulator<A, B>>);
  static_assert(std::is_same_v<Merged, TypeAccumulator<A, B, C, D, E>>);
}

TEST(TypeAccumulatorTest, JoinIfFiltersRhsUsingPredicate) {
  using Filtered = TypeAccumulator<A>::JoinIf<OnlyIfNotTooLarge, TypeAccumulator<B, C, D, A, E, A>>;

  static_assert(std::is_same_v<Filtered, TypeAccumulator<A, B, C, D, A>>);
}

TEST(TypeAccumulatorTest, MemberMapTransformsAccumulatorTypes) {
  using EmptyMapped = TypeAccumulator<>::Map<RotateTag>;
  using Mapped = TypeAccumulator<A, B>::Map<RotateTag>;

  static_assert(std::is_same_v<EmptyMapped, TypeAccumulator<>>);
  static_assert(std::is_same_v<Mapped, TypeAccumulator<B, C>>);
}

TEST(TypeAccumulatorTest, NamespaceMapBuildsTypeAccumulatorFromContainer) {
  constexpr std::array<int, 0> EMPTY_VALUES{};
  constexpr std::array<int, 3> VALUES{1, 2, 3};

  using EmptyResult = MapToTypes<IntConstantTag, EMPTY_VALUES>;
  using Result = MapToTypes<IntConstantTag, VALUES>;

  static_assert(std::is_same_v<EmptyResult, TypeAccumulator<>>);
  static_assert(std::is_same_v<Result, TypeAccumulator<std::integral_constant<int, 1>,  //
                                                       std::integral_constant<int, 2>,  //
                                                       std::integral_constant<int, 3>>>);
}

TEST(TypeAccumulatorTest, AppendIfEvaluatesCandidateTypeRatherThanExistingElements) {
  // B matches IsBOrC, but candidate type D does not.
  using Result = TypeAccumulator<B>::AppendIf<IsBOrC, D>;
  static_assert(std::is_same_v<Result, TypeAccumulator<B>>);
}

TEST(TypeAccumulatorTest, NamespaceMapSupportsTupleContainer) {
  static constexpr std::array<int, 2> PAIR{42, 1};
  using Mapped = MapToTypes<IntConstantTag, PAIR>;

  static_assert(std::is_same_v<Mapped, TypeAccumulator<std::integral_constant<int, 42>,
                                                       std::integral_constant<int, 1>>>);
}

TEST(TypeAccumulatorTest, ForEachWorksAtRuntime) {
  const auto values = TypeAccumulator<A, B>::for_each([]<typename T>() noexcept { return 1; });
  EXPECT_EQ(std::get<0>(values), 1);
  EXPECT_EQ(std::get<1>(values), 1);
}

TEST(TypeAccumulatorTest, ForEachInvokesCallableAtRuntime) {
  int call_count = 0;
  const auto values = TypeAccumulator<A, C, E>::for_each([&]<typename T>() noexcept {
    ++call_count;
    return T::value;
  });

  EXPECT_EQ(call_count, 3);
  EXPECT_EQ(std::get<0>(values), 1);
  EXPECT_EQ(std::get<1>(values), 3);
  EXPECT_EQ(std::get<2>(values), 5);
}

}  // namespace tvsc::hal2::devices
