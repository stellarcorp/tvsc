#pragma once

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace tvsc::hal2::devices {

namespace internal {

template <template <typename> class Predicate, typename... Ts>
struct MatchImpl;

template <template <typename> class Predicate, bool first_is_match, typename First,
          typename... Rest>
struct MatchBranch;

template <template <typename> class Predicate, typename First, typename... Rest>
struct MatchBranch<Predicate, true, First, Rest...> final {
  using type = First;
};

template <template <typename> class Predicate, typename First, typename... Rest>
struct MatchBranch<Predicate, false, First, Rest...> final {
  using type = typename MatchImpl<Predicate, Rest...>::type;
};

template <template <typename> class Predicate, typename First, typename... Rest>
struct MatchImpl<Predicate, First, Rest...> final {
  using type = typename MatchBranch<Predicate, Predicate<First>::value, First, Rest...>::type;
};

template <template <typename> class Predicate>
struct MatchImpl<Predicate> final {
  // No type matching Predicate.
};

template <typename Accumulator, typename T>
struct NotInAccumulator {
  static constexpr bool value = !Accumulator::template contains<T>;
};

template <template <typename Accumulator, typename Type> class Predicate,  //
          typename Accumulator,                                            //
          typename... Remaining>
struct ConcatIfImpl;

template <template <typename Accumulator, typename Type> class Predicate, typename FirstAccumulator,
          typename SecondAccumulator>
struct JoinIfImpl;

}  // namespace internal

template <typename... Types>
struct TypeAccumulator final {
  static constexpr std::size_t size{sizeof...(Types)};

  /**
   * True if Type is already contained in Types.
   */
  template <typename Type>
  static constexpr bool contains{(std::is_same_v<Type, Types> or ...)};

  /**
   * True if any type satisfies the Predicate.
   */
  template <template <typename Type> class Predicate>
  static constexpr bool has_match{(Predicate<Types>::value or ...)};

  /**
   * Apply a function to every type in Types, returning the result as a tuple of values.
   */
  template <typename Fn>
  static constexpr auto for_each(Fn&& fn) {
    return std::tuple { fn.template operator()<Types>()... };
  }

  /**
   * Append a new type to Types.
   */
  template <typename Type>
  using Append = TypeAccumulator<Types..., Type>;

  template <typename Type>
  using AppendUnique = std::conditional_t<contains<Type>,                  //
                                          TypeAccumulator<Types...>,       //
                                          TypeAccumulator<Types..., Type>  //
                                          >;

  /**
   * Append a new Type to Types if that new Type matches the Predicate.
   */
  template <template <typename Type> class Predicate, typename Type>
  using AppendIf = std::conditional_t<Predicate<Type>::value,           //
                                      TypeAccumulator<Types..., Type>,  //
                                      TypeAccumulator<Types...>         //
                                      >;

  /**
   * Concatenate multiple OtherTypes to Types.
   */
  template <typename... OtherTypes>
  using Concat = TypeAccumulator<Types..., OtherTypes...>;

  /**
   * Build a union of OtherTypes with Types. Each unique type in OtherTypes is appended to Types if
   * it is not already present. If the types in Types are unique, the result will not contain any
   * duplicate types.
   */
  template <typename... OtherTypes>
  using ConcatUnique = typename internal::ConcatIfImpl<internal::NotInAccumulator, TypeAccumulator,
                                                       OtherTypes...>::type;

  /**
   * Concatenate OtherTypes to Types for each of the OtherTypes that match the Predicate. Note that
   * the Predicate takes both the Type being evaluated and the TypeAccumulator at the current state
   * in the concatenation. This allows the Predicate to examine the current TypeAccumulator. The
   * OtherTypes are evaluated left to right by unfolding with typename First, typename... Rest.
   */
  template <template <typename Accumulator, typename Type> class Predicate, typename... OtherTypes>
  using ConcatIf = typename internal::ConcatIfImpl<Predicate, TypeAccumulator, OtherTypes...>::type;

  /**
   * Join this accumulator with RhsAccumulator. The result is a TypeAccumulator with the types
   * from this accumulator followed by the types from RhsAccumulator.
   */
  template <typename RhsAccumulator>
  using Join = typename decltype([]<typename... RhsTypes>(TypeAccumulator<RhsTypes...>) {
    return std::type_identity<TypeAccumulator<Types..., RhsTypes...>>{};
  }(RhsAccumulator{}))::type;

  /**
   * Join unique types from RhsAccumulator with the types of this accumulator to create a new
   * TypeAccumulator. The result is a TypeAccumulator with the types from this accumulator followed
   * by the types from RhsAccumulator that are unique in the combined accumulator. If the types in
   * this accumulator are unique, the result will not contain any duplicate types.
   */
  template <typename RhsAccumulator>
  using JoinUnique = typename internal::JoinIfImpl<internal::NotInAccumulator, TypeAccumulator,
                                                   RhsAccumulator>::type;

  /**
   * Join the types from RhsAccumulator that match the Predicate into the types of this accumulator.
   */
  template <template <typename Accumulator, typename Type> class Predicate, typename RhsAccumulator>
  using JoinIf = typename internal::JoinIfImpl<Predicate, TypeAccumulator, RhsAccumulator>::type;

  // Helper types to instantiate a target class template based on the accumulated types.
  template <template <typename...> class Target>
  using Instantiate = Target<Types...>;

  template <template <typename...> class Target, typename... Prefix>
  using InstantiateWithPrefix = Target<Prefix..., Types...>;

  /**
   * The first Type in Types... that matches the given Predicate.
   */
  template <template <typename> class Predicate>
    requires(has_match<Predicate>)
  using Match = typename internal::MatchImpl<Predicate, Types...>::type;

  /**
   * Map each of the types in this TypeAccumulator to a corresponding type as given by
   * Fn. Fn is a metafunction that declares a type based on its template parameter.
   */
  template <template <typename> class Fn>
  using Map = TypeAccumulator<typename Fn<Types>::type...>;
};

/**
 * Map a container of values into a TypeAccumulator using the FunctionType.
 */
template <template <auto> class FunctionType, auto container>
using MapToTypes =
    typename decltype([]<std::size_t... indices>(std::index_sequence<indices...>) consteval {
      return std::type_identity<
          TypeAccumulator<typename FunctionType<std::get<indices>(container)>::type...>>{};
    }(std::make_index_sequence<std::tuple_size_v<decltype(container)>>{}))::type;

namespace internal {

template <template <typename, typename> class Predicate, typename Accumulator,
          typename... Remaining>
struct ConcatIfImpl final {
  using type = Accumulator;
};

template <template <typename Accumulator, typename Type> class Predicate,
          typename... AccumulatorTypes, typename First, typename... Rest>
struct ConcatIfImpl<Predicate, TypeAccumulator<AccumulatorTypes...>, First, Rest...> final {
  using CurrentAccumulator = TypeAccumulator<AccumulatorTypes...>;
  using NextAccumulator = std::conditional_t<               //
      Predicate<CurrentAccumulator, First>::value,          //
      typename CurrentAccumulator::template Append<First>,  //
      CurrentAccumulator>;
  using type = typename ConcatIfImpl<Predicate, NextAccumulator, Rest...>::type;
};

template <template <typename, typename> class Predicate, typename FirstAccumulator,
          typename... SecondTypes>
struct JoinIfImpl<Predicate, FirstAccumulator, TypeAccumulator<SecondTypes...>> final {
  using type = FirstAccumulator;
};

template <template <typename Accumulator, typename Type> class Predicate, typename FirstAccumulator,
          typename SecondAccumulatorHead, typename... SecondAccumulatorTail>
struct JoinIfImpl<Predicate, FirstAccumulator,
                  TypeAccumulator<SecondAccumulatorHead, SecondAccumulatorTail...>>
    final {
  using NextAccumulator = std::conditional_t<                             //
      Predicate<FirstAccumulator, SecondAccumulatorHead>::value,          //
      typename FirstAccumulator::template Append<SecondAccumulatorHead>,  //
      FirstAccumulator>;
  using type = typename JoinIfImpl<Predicate, NextAccumulator,
                                   TypeAccumulator<SecondAccumulatorTail...>>::type;
};

}  // namespace internal

}  // namespace tvsc::hal2::devices
