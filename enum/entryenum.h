/*
 * Copyright (C) 2023 YTX
 *
 * This file is part of YTX.
 *
 * YTX is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YTX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YTX. If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

/** @brief Operation */
enum class MarkOperation : int { kUnmark = 0, kMark };

/** @brief Lock operation */
enum class LockOperation : int { kUnlock = 0, kLock };

enum class NumericSide { kDebit, kCredit };

// defining entry column
enum class EntryEnum {
    // --- Hidden ---
    kLhsNode,
    // --- Visible ---
    kIssuedTime,
    kLhsRate,
    kCode,
    kDescription,
    kTag,
    kDocument,
    kMarkStatus,
    kLockStatus,
    kRhsNode,
    kDebit,
    kCredit,
    kBalance,
};

enum class EntryEnumF {
    // --- Hidden ---
    kLhsNode,
    // --- Visible ---
    kIssuedTime,
    kLhsRate,
    kCode,
    kDescription,
    kCashKind,
    kTag,
    kDocument,
    kMarkStatus,
    kLockStatus,
    kRhsNode,
    kDebit,
    kCredit,
    kBalance,
};

// FullEntryEnumP is same as EntryEnumP
enum class EntryEnumP {
    // --- Hidden ---
    kLhsNode,
    // --- Visible ---
    kIssuedTime,
    kCode,
    kDescription,
    kTag,
    kDocument,
    kMarkStatus,
    kRhsNode,
    kUnitPrice,
    kExternalSku,
};

// FullEntryEnumO is same as EntryEnumO
enum class EntryEnumO {
    // --- Hidden ---
    kLhsNode,
    // --- Visible ---
    kIssuedTime,
    kRhsNode,
    kCount,
    kMeasure,
    kUnitPrice,
    kInitial,
    kMarkStatus,
    kDescription,
    kTag,
    kDocument,
    kExternalSku,
};

// FullEntryEnumR is same as EntryEnumR
enum class EntryEnumR {
    // --- Hidden ---
    kLhsNode,
    // --- Visible ---
    kIssuedTime,
    kDescription,
    kInitial,
    kMarkStatus,
    kTag,
    kDocument,
};

enum class FullEntryEnum {
    kIssuedTime,
    kCode,
    kLhsNode,
    kLhsRate,
    kLhsDebit,
    kLhsCredit,
    kDescription,
    kTag,
    kDocument,
    kMarkStatus,
    kLockStatus,
    kRhsCredit,
    kRhsDebit,
    kRhsRate,
    kRhsNode,
};

enum class FullEntryEnumF {
    kIssuedTime,
    kCode,
    kLhsNode,
    kLhsRate,
    kLhsDebit,
    kLhsCredit,
    kDescription,
    kCashKind,
    kTag,
    kDocument,
    kMarkStatus,
    kLockStatus,
    kRhsCredit,
    kRhsDebit,
    kRhsRate,
    kRhsNode,
};
