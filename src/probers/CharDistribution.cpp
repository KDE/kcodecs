/*  -*- C++ -*-
    SPDX-FileCopyrightText: 1998 Netscape Communications Corporation <developer@mozilla.org>

    SPDX-License-Identifier: MIT
*/

#include "CharDistribution.h"

#include "tables/Big5Freq.tab"
#include "tables/EUCKRFreq.tab"
#include "tables/GB2312Freq.tab"
#include "tables/JISFreq.tab"

#include <format>

#define SURE_YES 0.99f
#define SURE_NO 0.01f

namespace
{
template<size_t N>
constexpr const auto orderToCategory(const std::array<const short, N> charOrder)
{
    std::array<uint8_t, N> category;
    for (size_t i = 0; i < N; i++) {
        category[i] = std::min(7, charOrder[i] / 256);
    }

    return category;
}
static constexpr auto EUCKRCodeCategory = orderToCategory(EUCKRCodeToFreqOrder);
static constexpr auto Big5CodeCategory = orderToCategory(Big5CodeToFreqOrder);
static constexpr auto GB2312CodeCategory = orderToCategory(GB2312CodeToFreqOrder);
static constexpr auto JISCodeCategory = orderToCategory(JISCodeToFreqOrder);
}

namespace kencodingprober
{
// return confidence base on received data
float CharDistributionAnalysis::GetConfidence()
{
    // if we didn't receive any character in our consideration range, return negative answer
    if (mTotalChars == 0) {
        return SURE_NO;
    }

    auto freqChars = mCategoryFrequency[0] + mCategoryFrequency[1];
    if (mTotalChars != freqChars) {
        float r = freqChars / ((mTotalChars - freqChars) * mTypicalDistributionRatio);

        if (r < SURE_YES) {
            return r;
        }
    }
    // normalize confidence, (we don't want to be 100% sure)
    return SURE_YES;
}

std::string CharDistributionAnalysis::StatusOutput()
{
    return std::format( //
        "{:1.3f} [Dist] [{} {} {} {} {} {} {} {} / {}]",
        GetConfidence(),
        mCategoryFrequency[0],
        mCategoryFrequency[1],
        mCategoryFrequency[2],
        mCategoryFrequency[3],
        mCategoryFrequency[4],
        mCategoryFrequency[5],
        mCategoryFrequency[6],
        mCategoryFrequency[7],
        mTotalChars);
}

EUCKRDistributionAnalysis::EUCKRDistributionAnalysis()
{
    mCodeToCategory = std::span{EUCKRCodeCategory.data(), EUCKRCodeCategory.size()};
    mTypicalDistributionRatio = EUCKR_TYPICAL_DISTRIBUTION_RATIO;
}

GB2312DistributionAnalysis::GB2312DistributionAnalysis()
{
    mCodeToCategory = std::span{GB2312CodeCategory.data(), GB2312CodeCategory.size()};
    mTypicalDistributionRatio = GB2312_TYPICAL_DISTRIBUTION_RATIO;
}

Big5DistributionAnalysis::Big5DistributionAnalysis()
{
    mCodeToCategory = std::span{Big5CodeCategory.data(), Big5CodeCategory.size()};
    mTypicalDistributionRatio = BIG5_TYPICAL_DISTRIBUTION_RATIO;
}

SJISDistributionAnalysis::SJISDistributionAnalysis()
{
    mCodeToCategory = std::span{JISCodeCategory.data(), JISCodeCategory.size()};
    mTypicalDistributionRatio = JIS_TYPICAL_DISTRIBUTION_RATIO;
}

EUCJPDistributionAnalysis::EUCJPDistributionAnalysis()
{
    mCodeToCategory = std::span{JISCodeCategory.data(), JISCodeCategory.size()};
    mTypicalDistributionRatio = JIS_TYPICAL_DISTRIBUTION_RATIO;
}
}
