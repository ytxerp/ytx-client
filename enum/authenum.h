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

enum class RegisterOutcome {
    kSuccess = 0,
    kEmailAlreadyExists = 1,
    kServerError = 2,
};

enum class LoginOutcome {
    kSuccess = 0,
    kInvalidCredentials = 1,
    kWorkspaceNotFound = 2,
    kWorkspaceExpired = 3,
    kWorkspaceAccessPending = 4,
    kServerError = 5,
};

enum class AccountUsernameOutcome {
    kSuccess = 0,
    kInvalidFormat = 1,
    kAlreadyExists = 2,
    kUserNotFound = 3,
};
