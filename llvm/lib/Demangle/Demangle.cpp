//===-- Demangle.cpp - Common demangling functions ------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//
///
/// \file This file contains definitions of common demangling functions.
///
//===----------------------------------------------------------------------===//

#include "llvm/Demangle/Demangle.h"
#include "llvm/Demangle/StringViewExtras.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <string_view>

using llvm::itanium_demangle::starts_with;

std::string llvm::demangle(std::string_view MangledName) {
  std::string Result;

  if (nonMicrosoftDemangle(MangledName, Result))
    return Result;

  if (starts_with(MangledName, '_') &&
      nonMicrosoftDemangle(MangledName.substr(1), Result,
                           /*CanHaveLeadingDot=*/false))
    return Result;

  if (char *Demangled = microsoftDemangle(MangledName, nullptr, nullptr)) {
    Result = Demangled;
    std::free(Demangled);
  } else {
    Result = MangledName;
  }
  return Result;
}

static bool isItaniumEncoding(std::string_view S) {
  if (starts_with(S, "__alloc_token_")) {
    S.remove_prefix(sizeof("__alloc_token_") - 1);
    if (!S.empty() && std::isdigit(S[0])) {
      while (!S.empty() && std::isdigit(S[0]))
        S.remove_prefix(1);
      if (starts_with(S, "_"))
        S.remove_prefix(1);
    }
  }
  // Itanium demangler supports prefixes with 1-4 underscores.
  const size_t Pos = S.find_first_not_of('_');
  return Pos > 0 && Pos <= 4 && S[Pos] == 'Z';
}

static bool isRustEncoding(std::string_view S) { return starts_with(S, "_R"); }

static bool isDLangEncoding(std::string_view S) { return starts_with(S, "_D"); }

llvm::KairoDemanglerTy llvm::KairoDemangler = nullptr;

// A refused symbol comes back with its unprintable bytes escaped, so a name
// that has one cannot be told from a demangled one.
static bool isKairoEncoding(std::string_view S) {
  auto IsPrintable = [](char C) { return C >= ' ' && C <= '~'; };
  return starts_with(S, "_K") && std::all_of(S.begin(), S.end(), IsPrintable);
}

static char *kairoDemangle(std::string_view S) {
  if (!llvm::KairoDemangler)
    return nullptr;
  size_t Size = llvm::KairoDemangler(S.data(), S.size(), nullptr, 0, 0) + 1;
  char *Text = static_cast<char *>(std::malloc(Size));
  if (!Text)
    return nullptr;
  llvm::KairoDemangler(S.data(), S.size(), Text, Size, 0);
  if (S != Text)
    return Text;
  std::free(Text);
  return nullptr;
}

bool llvm::nonMicrosoftDemangle(std::string_view MangledName,
                                std::string &Result, bool CanHaveLeadingDot,
                                bool ParseParams) {
  char *Demangled = nullptr;

  // Do not consider the dot prefix as part of the demangled symbol name.
  if (CanHaveLeadingDot && MangledName.size() > 0 && MangledName[0] == '.') {
    MangledName.remove_prefix(1);
    Result = ".";
  }

  if (isItaniumEncoding(MangledName))
    Demangled = itaniumDemangle(MangledName, ParseParams);
  else if (isRustEncoding(MangledName))
    Demangled = rustDemangle(MangledName);
  else if (isDLangEncoding(MangledName))
    Demangled = dlangDemangle(MangledName);
  else if (isKairoEncoding(MangledName))
    Demangled = kairoDemangle(MangledName);

  if (!Demangled)
    return false;

  Result += Demangled;
  std::free(Demangled);
  return true;
}
