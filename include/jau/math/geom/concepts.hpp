/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright Gothel Software e.K.
 *
 * SPDX-License-Identifier: MIT
 *
 * This Source Code Form is subject to the terms of the MIT License
 * If a copy of the MIT was not distributed with this file,
 * you can obtain one at https://opensource.org/license/mit/.
 */
#ifndef JAU_MATH_GEOM_CONCEPTS_HPP_
#define JAU_MATH_GEOM_CONCEPTS_HPP_

#include <string>

#include <jau/math/geom/aabbox3f.hpp>

namespace jau::math::geom {
    /** Concept for partial reading-access of an geometric outline container. */
    template<typename T>
    concept OutlinesReadOnlyConcept = requires(T t) {
        typename T::size_type;

        /** Returns the number of outlines. */
        { t.outlineCount() } -> std::same_as<typename T::size_type>;

        /** Returns the total vertex number of all outlines. */
        { t.vertexCount() } -> std::same_as<typename T::size_type>;

        /// Returns the bounding box of this OutlineShape
        { t.bounds() } -> std::same_as<const AABBox3f&>;

        /**
         * Returns whether at least one `polyline` outline is of complex shape.
         *
         * A polyline with less than 3 elements is marked a simple shape for simplicity.
         */
        { t.isComplex() } -> std::same_as<bool>;

        /// Returns a brief string representation of this OutlineShape
        { t.toString() } -> std::same_as<std::string>;
    };
}  // namespace jau::math::geom

#endif  // JAU_MATH_GEOM_CONCEPTS_HPP_
