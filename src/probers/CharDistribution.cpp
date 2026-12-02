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

    float charCount = 0.0f;
    float charWeight = 0.0f;
    const auto cdfBins = mCategoryCDF.size();
    for (size_t i = cdfBins; i > 0; i--) {
        charCount += mCategoryFrequency[i - 1];
        float invCDF = 1.0f - mCategoryCDF[i - 1];
        // Add some bias, to reduce the effect of unlikely code points
        invCDF += 0.100f;
        charWeight += charCount / invCDF;
    }

    // Add bias to reduce confidence for low counts
    float confidence = ((charCount + 0.1) * cdfBins) / (charWeight + 3.2);

    return std::min(confidence, SURE_YES);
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
    : CharDistributionAnalysis(EUCKRCategoryCDF)
{
    mCodeToCategory = std::span{EUCKRCodeCategory.data(), EUCKRCodeCategory.size()};
}

GB2312DistributionAnalysis::GB2312DistributionAnalysis()
    : CharDistributionAnalysis(GB2312CategoryCDF)
{
    mCodeToCategory = std::span{GB2312CodeCategory.data(), GB2312CodeCategory.size()};
}

Big5DistributionAnalysis::Big5DistributionAnalysis()
    : CharDistributionAnalysis(Big5CategoryCDF)
{
    mCodeToCategory = std::span{Big5CodeCategory.data(), Big5CodeCategory.size()};
}

SJISDistributionAnalysis::SJISDistributionAnalysis()
    : CharDistributionAnalysis(JISCategoryCDF)
{
    mCodeToCategory = std::span{JISCodeCategory.data(), JISCodeCategory.size()};
}

EUCJPDistributionAnalysis::EUCJPDistributionAnalysis()
    : CharDistributionAnalysis(JISCategoryCDF)
{
    mCodeToCategory = std::span{JISCodeCategory.data(), JISCodeCategory.size()};
}
}
