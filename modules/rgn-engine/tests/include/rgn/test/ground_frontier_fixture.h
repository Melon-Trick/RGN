#pragma once
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_path.h>

#include <memory>
namespace rgn::test {
// Retained leaf from the post-action Undulating hold: 72 source samples with
// their original speed/curvature/facing metadata and seven selected cells.
// Geometry alone (all speeds replaced with 1) does NOT reproduce this failure.
// These are fixture literals, not production policy or a second Ground solver.
inline rgn::Path capturedGroundFrontierPath() {
    auto snapshot = std::make_shared<rgn::NavigationCorridorSnapshot>();
    snapshot->domain = rgn::navigation_domains::ground;
    snapshot->source = 1;
    snapshot->bakedAgentRadius = .6F;
    snapshot->bakedAgentHeight = 2;
    snapshot->bakedVerticalResolution = .2F;
    snapshot->vertices = {
        {5044.70605F, 5026.25195F, -3.25477982F},   {5044.40576F, 5031.05176F, 0.14522028F},
        {5055.80615F, 5036.45166F, -3.4547801F},    {5066.00586F, 5026.85156F, -2.05478001F},
        {5056.40576F, 5015.15186F, -2.65477991F},   {5051.00586F, 5015.75195F, -0.254779816F},
        {5053.70605F, 5015.45166F, -1.8547802F},    {5051.27588F, 5017.52197F, -0.0547800064F},
        {5050.10596F, 5017.25195F, 0.345220089F},   {5048.30615F, 5020.25195F, -0.254780293F},
        {5051.32422F, 5019.37451F, 0.545219898F},   {5045.60596F, 5024.75195F, -3.05478001F},
        {5047.7002F, 5024.77197F, -1.8547802F},     {5045.91846F, 5026.57031F, -2.65478015F},
        {5044.60596F, 5027.85156F, -2.4547801F},    {5047.68262F, 5030.16064F, -0.254780293F},
        {5047.25586F, 5032.40186F, 1.1452198F},     {5048.68115F, 5033.07666F, 1.1452198F},
        {5049.51904F, 5031.9458F, 0.545219898F},    {5051.53076F, 5034.42676F, -0.254780293F},
        {5053.13086F, 5033.76514F, -1.05478024F},   {5058.35596F, 5034.05176F, -1.8547802F},
        {5056.69482F, 5033.73145F, -1.8547802F},    {5060.90576F, 5031.65186F, 0.145219803F},
        {5056.71289F, 5030.1665F, 1.5452199F},      {5062.18115F, 5030.45166F, 0.545219898F},
        {5060.27686F, 5028.38086F, 1.94521999F},    {5064.73096F, 5028.05176F, -0.854780197F},
        {5063.91846F, 5026.52246F, -0.654779911F},  {5064.93945F, 5025.55176F, -1.4547801F},
        {5062.80615F, 5022.95166F, 0.545219898F},   {5061.73926F, 5021.65186F, 1.1452198F},
        {5060.29443F, 5024.74414F, 2.5452199F},     {5060.67285F, 5020.35156F, 1.1452198F},
        {5058.52393F, 5021.12646F, 2.34522009F},    {5059.60596F, 5019.05176F, 0.745219707F},
        {5057.47266F, 5016.45166F, -1.65478015F},   {5056.72998F, 5019.354F, 1.1452198F},
        {5054.8999F, 5017.54834F, -0.654779911F},   {5049.49414F, 5021.18066F, -0.0547800064F},
        {5053.08301F, 5031.97217F, -0.0547800064F}, {5054.91309F, 5033.77832F, -1.65478015F},
        {5058.47607F, 5022.94531F, 3.34521961F},    {5053.10596F, 5019.32764F, 0.745219707F},
        {5053.11816F, 5021.14697F, 1.94521999F},    {5049.52441F, 5028.36182F, 0.145219803F},
        {5051.32422F, 5024.73828F, 1.5452199F},     {5051.30664F, 5030.12695F, 0.745219707F},
        {5054.9248F, 5031.92578F, -0.254780293F},   {5056.71289F, 5028.35449F, 2.94521999F},
        {5060.29443F, 5026.55615F, 2.34522009F},    {5058.51221F, 5024.73096F, 3.74522018F},
        {5056.68213F, 5021.17334F, 2.5452199F},     {5053.13037F, 5022.96582F, 2.74521971F},
        {5054.93066F, 5030.15332F, 1.5452199F},     {5058.5127F, 5026.54297F, 3.34521961F},
        {5056.73047F, 5024.77783F, 4.1452198F},     {5056.69434F, 5022.93213F, 3.74522018F},
        {5054.91211F, 5022.979F, 3.54522038F},      {5053.10645F, 5026.56299F, 2.94521999F},
        {5054.88818F, 5024.76465F, 3.94521999F},    {5053.08887F, 5028.32812F, 2.34522009F},
        {5056.73047F, 5026.52979F, 3.94521999F},    {5054.88867F, 5026.57617F, 3.74522018F},
        {5044.40576F, 5025.65186F, -3.65477991F},   {5044.70605F, 5026.25195F, -3.25477982F},
        {5051.00586F, 5015.75195F, -0.254779816F},  {5050.06299F, 5017.16602F, 0.545219898F},
        {5050.10596F, 5017.25195F, 0.345220089F},   {5049.12012F, 5018.58057F, 0.345220089F},
        {5048.30615F, 5020.25195F, -0.254780293F},  {5047.23438F, 5021.40869F, -1.05478024F},
        {5045.34863F, 5024.2373F, -3.25478029F},    {5045.60596F, 5024.75195F, -3.05478001F},
        {5040.20605F, 5019.35156F, 0.14522028F},    {5043.20605F, 5025.65186F, -3.4547801F},
        {5044.40576F, 5025.65186F, -3.65477991F},   {5051.00586F, 5015.75195F, -0.254779816F},
        {5050.40576F, 5015.15186F, 0.14522028F},    {5040.20605F, 5018.45166F, 0.545219898F},
        {5043.60596F, 5017.35156F, 1.74521971F},    {5041.70605F, 5022.50195F, -2.25478005F},
        {5044.10596F, 5021.12744F, -1.8547802F},    {5044.12988F, 5022.9541F, -2.8547802F},
        {5045.34863F, 5024.2373F, -3.25478029F},    {5047.23438F, 5021.40869F, -1.05478024F},
        {5049.12012F, 5018.58057F, 0.345220089F},   {5045.88184F, 5019.36133F, -0.0547800064F},
        {5050.06299F, 5017.16602F, 0.545219898F},   {5047.67578F, 5017.52197F, 0.945219994F},
        {5047.00586F, 5016.25195F, 2.1452198F},     {5050.40576F, 5015.15186F, 0.14522028F},
        {5039.60596F, 5018.15186F, 0.545219898F},   {5040.20605F, 5018.45166F, 0.545219898F},
        {5047.32031F, 5016.00879F, 2.1452198F},     {5047.00586F, 5016.25195F, 2.1452198F},
        {5045.77734F, 5016.4375F, 2.34522009F},     {5044.23438F, 5016.86621F, 2.34522009F},
        {5043.60596F, 5017.35156F, 1.74521971F},    {5039.60596F, 5018.15186F, 0.545219898F},
        {5050.40576F, 5015.15186F, 0.14522028F},    {5050.70605F, 5011.85156F, -0.0547800064F},
        {5051.60596F, 5000.75195F, 1.74522018F},    {5040.20605F, 5002.85156F, -1.25478005F},
        {5032.40576F, 5011.25195F, -3.25477982F},   {5033.52002F, 5010.05176F, -2.4547801F},
        {5033.60596F, 5012.40186F, -2.8547802F},    {5038.40576F, 5017.00195F, 0.945219994F},
        {5040.50684F, 5013.9751F, 2.94521999F},     {5044.23438F, 5016.86621F, 2.34522009F},
        {5042.28857F, 5013.92822F, 3.74522018F},    {5045.77734F, 5016.4375F, 2.34522009F},
        {5044.13086F, 5013.94141F, 3.94521999F},    {5047.32031F, 5016.00879F, 2.1452198F},
        {5045.9126F, 5013.95459F, 3.54522038F},     {5047.69482F, 5013.96777F, 2.5452199F},
        {5051.0918F, 5007.09473F, 0.345220089F},    {5049.52441F, 5008.53809F, 0.745219707F},
        {5049.49414F, 5004.98047F, 0.145219803F},   {5049.97754F, 5001.05176F, 0.145219803F},
        {5046.72021F, 5001.65186F, -2.25478005F},   {5047.7002F, 5003.14795F, -1.05478024F},
        {5045.0918F, 5001.95166F, -2.8547802F},     {5045.91797F, 5003.13477F, -1.8547802F},
        {5041.83447F, 5002.55176F, -2.25478005F},   {5044.08789F, 5004.94092F, -0.654779911F},
        {5040.52393F, 5004.97461F, -0.454780102F},  {5037.97754F, 5005.25195F, 0.345220089F},
        {5036.86328F, 5006.45166F, 0.145219803F},   {5038.67627F, 5006.7334F, 0.345220089F},
        {5035.74902F, 5007.65186F, -0.254780293F},  {5036.93018F, 5008.56592F, -0.0547800064F},
        {5040.53027F, 5012.12939F, 2.94521999F},    {5047.7002F, 5010.32373F, 2.34522009F},
        {5047.70605F, 5006.73975F, 0.745219707F},   {5044.09473F, 5012.15576F, 4.1452198F},
        {5045.87646F, 5012.16895F, 3.74522018F},    {5044.08203F, 5006.77295F, 1.1452198F},
        {5042.29443F, 5010.34424F, 3.54522038F},    {5042.3125F, 5012.14258F, 3.94521999F},
        {5045.91846F, 5010.37061F, 3.34521961F},    {5044.07617F, 5010.35742F, 3.74522018F},
        {5032.40576F, 5011.25195F, -3.25477982F},   {5032.40576F, 5012.45166F, -3.4547801F},
        {5035.40576F, 5017.85156F, -0.254779816F},  {5039.60596F, 5018.15186F, 0.545219898F},
        {5033.60596F, 5012.40186F, -2.8547802F},    {5033.15576F, 5013.80176F, -2.8547802F},
        {5038.40576F, 5017.00195F, 0.945219994F},   {5031.20605F, 5013.35156F, -3.4547801F},
        {5035.10596F, 5018.45166F, 0.14522028F},    {5035.40576F, 5017.85156F, -0.254779816F},
        {5032.40576F, 5012.45166F, -3.4547801F},    {5033.15576F, 5013.80176F, -2.8547802F},
        {5032.18115F, 5014.62695F, -2.8547802F}};
    snapshot->triangles = {
        {6, 5, 7},       {5, 8, 7},       {8, 9, 10},      {9, 11, 12},     {11, 0, 13},
        {0, 14, 13},     {14, 1, 15},     {1, 16, 15},     {16, 17, 18},    {17, 19, 18},
        {19, 2, 20},     {2, 21, 22},     {21, 23, 24},    {23, 25, 26},    {25, 27, 28},
        {27, 3, 28},     {3, 29, 28},     {29, 30, 28},    {30, 31, 32},    {31, 33, 34},
        {33, 35, 34},    {35, 36, 37},    {36, 4, 38},     {4, 6, 38},      {6, 7, 38},
        {7, 8, 10},      {10, 9, 39},     {12, 11, 13},    {9, 12, 39},     {13, 14, 15},
        {15, 16, 18},    {18, 19, 40},    {20, 2, 41},     {19, 20, 40},    {22, 21, 24},
        {2, 22, 41},     {24, 23, 26},    {26, 25, 28},    {28, 30, 32},    {32, 31, 42},
        {31, 34, 42},    {34, 35, 37},    {37, 36, 38},    {38, 7, 43},     {7, 10, 43},
        {10, 39, 44},    {12, 13, 45},    {39, 12, 46},    {13, 15, 45},    {15, 18, 45},
        {18, 40, 47},    {20, 41, 48},    {40, 20, 48},    {22, 24, 48},    {41, 22, 48},
        {24, 26, 49},    {26, 28, 50},    {28, 32, 50},    {32, 42, 51},    {42, 34, 52},
        {34, 37, 52},    {37, 38, 43},    {43, 10, 44},    {44, 39, 53},    {12, 45, 46},
        {39, 46, 53},    {45, 18, 47},    {47, 40, 54},    {40, 48, 54},    {48, 24, 54},
        {49, 26, 55},    {24, 49, 54},    {26, 50, 55},    {50, 32, 55},    {51, 42, 56},
        {32, 51, 55},    {42, 52, 57},    {52, 37, 43},    {43, 44, 52},    {44, 53, 58},
        {46, 45, 59},    {53, 46, 60},    {45, 47, 61},    {47, 54, 61},    {49, 55, 62},
        {54, 49, 63},    {56, 42, 57},    {51, 56, 55},    {57, 52, 58},    {52, 44, 58},
        {58, 53, 60},    {59, 45, 61},    {46, 59, 60},    {61, 54, 63},    {62, 55, 56},
        {49, 62, 63},    {56, 57, 58},    {58, 60, 56},    {59, 61, 63},    {60, 59, 63},
        {62, 56, 60},    {63, 62, 60},    {66, 67, 68},    {67, 69, 68},    {69, 70, 68},
        {69, 71, 70},    {71, 72, 70},    {72, 73, 70},    {72, 64, 73},    {64, 65, 73},
        {80, 79, 74},    {74, 81, 82},    {81, 75, 83},    {75, 76, 83},    {76, 84, 83},
        {84, 85, 83},    {85, 86, 87},    {86, 88, 89},    {88, 77, 78},    {78, 90, 88},
        {90, 80, 87},    {80, 74, 82},    {82, 81, 83},    {83, 85, 82},    {87, 86, 89},
        {85, 87, 82},    {89, 88, 90},    {87, 80, 82},    {90, 87, 89},    {91, 94, 95},
        {94, 96, 95},    {96, 97, 95},    {97, 98, 95},    {97, 93, 98},    {97, 92, 93},
        {105, 104, 106}, {106, 107, 108}, {107, 99, 108},  {99, 109, 110},  {109, 111, 112},
        {111, 113, 114}, {113, 100, 115}, {100, 101, 115}, {101, 116, 117}, {116, 102, 118},
        {102, 119, 118}, {119, 120, 121}, {120, 122, 123}, {122, 124, 125}, {124, 103, 126},
        {103, 127, 126}, {127, 128, 129}, {128, 130, 131}, {130, 105, 131}, {105, 106, 131},
        {106, 108, 132}, {108, 99, 110},  {110, 109, 112}, {112, 111, 114}, {114, 113, 115},
        {115, 101, 133}, {117, 116, 134}, {101, 117, 133}, {116, 118, 134}, {118, 119, 121},
        {121, 120, 123}, {123, 122, 125}, {125, 124, 126}, {126, 127, 129}, {129, 128, 131},
        {131, 106, 132}, {132, 108, 110}, {110, 112, 135}, {112, 114, 136}, {114, 115, 136},
        {115, 133, 136}, {117, 134, 133}, {134, 118, 121}, {121, 123, 134}, {123, 125, 134},
        {125, 126, 137}, {126, 129, 138}, {129, 131, 138}, {131, 132, 138}, {132, 110, 139},
        {135, 112, 136}, {110, 135, 139}, {136, 133, 140}, {133, 134, 140}, {134, 125, 137},
        {137, 126, 138}, {138, 132, 139}, {135, 136, 140}, {139, 135, 141}, {140, 134, 137},
        {137, 138, 141}, {138, 139, 141}, {135, 140, 141}, {140, 137, 141}, {142, 143, 146},
        {143, 147, 146}, {147, 144, 146}, {144, 148, 146}, {144, 145, 148}, {152, 149, 153},
        {149, 154, 153}, {154, 151, 153}, {154, 150, 151}};
    snapshot->cells = {{583, 0, 6, 64, 0, 102, false},
                       {579, 64, 3, 10, 102, 8, false},
                       {578, 74, 6, 17, 110, 19, false},
                       {577, 91, 3, 8, 129, 6, false},
                       {530, 99, 6, 43, 135, 64, false},
                       {526, 142, 4, 7, 199, 5, false},
                       {524, 149, 4, 6, 204, 4, false}};
    rgn::Path path;
    path.points = {
        {{5044.45215F, 5030.31396F, -0.454176635F}}, {{5044.47021F, 5030.02393F, -0.689826846F}},
        {{5044.48828F, 5029.73389F, -0.925477028F}}, {{5044.50684F, 5029.44287F, -1.16187763F}},
        {{5044.5249F, 5029.15332F, -1.39712811F}},   {{5044.54297F, 5028.86328F, -1.63277829F}},
        {{5044.56104F, 5028.57324F, -1.86842847F}},  {{5044.5791F, 5028.2832F, -2.10407877F}},
        {{5044.59717F, 5027.99268F, -2.34012866F}},  {{5044.61572F, 5027.70215F, -2.52935672F}},
        {{5044.63379F, 5027.41211F, -2.67444134F}},  {{5044.65186F, 5027.12256F, -2.81927085F}},
        {{5044.66992F, 5026.83203F, -2.96461058F}},  {{5044.68799F, 5026.54199F, -3.1096952F}},
        {{5044.70605F, 5026.25195F, -3.25477982F}},  {{5044.60596F, 5026.05176F, -3.38816237F}},
        {{5044.50586F, 5025.85156F, -3.52154517F}},  {{5044.40576F, 5025.65186F, -3.65477991F}},
        {{5044.25586F, 5025.39453F, -3.5578692F}},   {{5044.10596F, 5025.1377F, -3.46109509F}},
        {{5043.95557F, 5024.88037F, -3.36410308F}},  {{5043.80566F, 5024.62305F, -3.26719236F}},
        {{5043.65576F, 5024.36621F, -3.17041826F}},  {{5043.50586F, 5024.10889F, -3.06734204F}},
        {{5043.35596F, 5023.85156F, -2.96401095F}},  {{5043.20605F, 5023.59473F, -2.86082101F}},
        {{5043.05566F, 5023.3374F, -2.75739527F}},   {{5042.90576F, 5023.08057F, -2.65420508F}},
        {{5042.75586F, 5022.82324F, -2.55087423F}},  {{5042.60596F, 5022.56592F, -2.42085958F}},
        {{5042.45605F, 5022.30908F, -2.25889373F}},  {{5042.30566F, 5022.05176F, -2.08426857F}},
        {{5042.15576F, 5021.79443F, -1.88243484F}},  {{5042.00586F, 5021.5376F, -1.68092394F}},
        {{5041.85596F, 5021.28027F, -1.47909021F}},  {{5041.70605F, 5021.02295F, -1.27725661F}},
        {{5041.55615F, 5020.76611F, -1.0757457F}},   {{5041.40576F, 5020.50879F, -0.873808563F}},
        {{5041.25586F, 5020.25195F, -0.672297597F}}, {{5041.10596F, 5019.99463F, -0.470463961F}},
        {{5040.95605F, 5019.7373F, -0.268630296F}},  {{5040.80615F, 5019.48047F, -0.02649731F}},
        {{5040.65625F, 5019.22314F, 0.228538856F}},  {{5040.50586F, 5018.96582F, 0.379377246F}},
        {{5040.35596F, 5018.70898F, 0.462190062F}},  {{5040.20605F, 5018.45166F, 0.545219898F}},
        {{5040.00586F, 5018.35156F, 0.545260668F}},  {{5039.80566F, 5018.25146F, 0.545301378F}},
        {{5039.60596F, 5018.15186F, 0.545219898F}},  {{5039.34033F, 5018.03711F, 0.551192999F}},
        {{5039.0752F, 5017.92236F, 0.557279766F}},   {{5038.80957F, 5017.80762F, 0.563252866F}},
        {{5038.54443F, 5017.69287F, 0.569339633F}},  {{5038.27881F, 5017.57812F, 0.575312734F}},
        {{5038.01367F, 5017.46387F, 0.581111073F}},  {{5037.74805F, 5017.34912F, 0.587084174F}},
        {{5037.48291F, 5017.23438F, 0.566951752F}},  {{5037.21729F, 5017.11963F, 0.400769383F}},
        {{5036.95215F, 5017.00488F, 0.234825954F}},  {{5036.68652F, 5016.89014F, 0.0686435774F}},
        {{5036.4209F, 5016.77539F, -0.097538799F}},  {{5036.15576F, 5016.66064F, -0.263482243F}},
        {{5035.89014F, 5016.5459F, -0.429664612F}},  {{5035.625F, 5016.43164F, -0.595454037F}},
        {{5035.35938F, 5016.31689F, -0.761636376F}}, {{5035.09424F, 5016.20215F, -0.92757982F}},
        {{5034.82861F, 5016.0874F, -1.09376216F}},   {{5034.56348F, 5015.97266F, -1.31349623F}},
        {{5034.29834F, 5015.85742F, -1.53467405F}},  {{5034.04248F, 5015.74756F, -1.67740536F}},
        {{5033.78662F, 5015.63672F, -1.82038641F}},  {{5033.53125F, 5015.52637F, -1.96297383F}}};
    path.points[0].direction = {0.0482879356F, -0.775217116F, -0.629846454F};
    path.points[0].facingDirection = {0.0482879356F, -0.775217116F, -0.629846454F};
    path.points[0].clearance = 0.600000024F;
    path.points[0].curvature = 0.00104164169F;
    path.points[0].recommendedSpeed = 1.0F;
    path.points[1].direction = {0.0482879393F, -0.775217175F, -0.629846454F};
    path.points[1].facingDirection = {0.0482879393F, -0.775217175F, -0.629846454F};
    path.points[1].clearance = 0.600000024F;
    path.points[1].curvature = 0.00130507932F;
    path.points[1].recommendedSpeed = 1.0F;
    path.points[2].direction = {0.0494274162F, -0.77522999F, -0.629742265F};
    path.points[2].facingDirection = {0.0494274162F, -0.77522999F, -0.629742265F};
    path.points[2].clearance = 0.600000024F;
    path.points[2].curvature = 0.00319143245F;
    path.points[2].recommendedSpeed = 1.0F;
    path.points[3].direction = {0.0483694188F, -0.77521801F, -0.629839122F};
    path.points[3].facingDirection = {0.0483694188F, -0.77521801F, -0.629839122F};
    path.points[3].clearance = 0.600000024F;
    path.points[3].curvature = 0.00305813528F;
    path.points[3].recommendedSpeed = 1.0F;
    path.points[4].direction = {0.0482879393F, -0.775217175F, -0.629846454F};
    path.points[4].facingDirection = {0.0482879393F, -0.775217175F, -0.629846454F};
    path.points[4].clearance = 0.600000024F;
    path.points[4].curvature = 0.00092360843F;
    path.points[4].recommendedSpeed = 1.0F;
    path.points[5].direction = {0.0482879393F, -0.775217175F, -0.629846454F};
    path.points[5].facingDirection = {0.0482879393F, -0.775217175F, -0.629846454F};
    path.points[5].clearance = 0.600000024F;
    path.points[5].curvature = 0.0F;
    path.points[5].recommendedSpeed = 1.0F;
    path.points[6].direction = {0.0482879281F, -0.775216997F, -0.629846632F};
    path.points[6].facingDirection = {0.0482879281F, -0.775216997F, -0.629846632F};
    path.points[6].clearance = 0.600000024F;
    path.points[6].curvature = 0.00130507932F;
    path.points[6].recommendedSpeed = 1.0F;
    path.points[7].direction = {0.048206728F, -0.775216281F, -0.629853725F};
    path.points[7].facingDirection = {0.048206728F, -0.775216281F, -0.629853725F};
    path.points[7].clearance = 0.600000024F;
    path.points[7].curvature = 0.00130398094F;
    path.points[7].recommendedSpeed = 1.0F;
    path.points[8].direction = {0.0534387417F, -0.836738169F, -0.544989467F};
    path.points[8].facingDirection = {0.0534387417F, -0.836738169F, -0.544989467F};
    path.points[8].clearance = 0.600000024F;
    path.points[8].curvature = 0.290859908F;
    path.points[8].recommendedSpeed = 1.0F;
    path.points[9].direction = {0.0556222349F, -0.892962396F, -0.446681589F};
    path.points[9].facingDirection = {0.0556222349F, -0.892962396F, -0.446681589F};
    path.points[9].clearance = 0.600000024F;
    path.points[9].curvature = 0.337287456F;
    path.points[9].recommendedSpeed = 1.0F;
    path.points[10].direction = {0.0557165705F, -0.892970979F, -0.446652412F};
    path.points[10].facingDirection = {0.0557165705F, -0.892970979F, -0.446652412F};
    path.points[10].clearance = 0.600000024F;
    path.points[10].curvature = 0.0F;
    path.points[10].recommendedSpeed = 1.0F;
    path.points[11].direction = {0.0555282123F, -0.892953694F, -0.446710616F};
    path.points[11].facingDirection = {0.0555282123F, -0.892953694F, -0.446710616F};
    path.points[11].clearance = 0.600000024F;
    path.points[11].curvature = 0.0F;
    path.points[11].recommendedSpeed = 1.0F;
    path.points[12].direction = {0.0556222349F, -0.892962396F, -0.446681589F};
    path.points[12].facingDirection = {0.0556222349F, -0.892962396F, -0.446681589F};
    path.points[12].clearance = 0.600000024F;
    path.points[12].curvature = 0.0F;
    path.points[12].recommendedSpeed = 1.0F;
    path.points[13].direction = {0.0556222349F, -0.892962396F, -0.446681589F};
    path.points[13].facingDirection = {0.0556222349F, -0.892962396F, -0.446681589F};
    path.points[13].clearance = 0.600000024F;
    path.points[13].curvature = 0.0F;
    path.points[13].recommendedSpeed = 1.0F;
    path.points[14].direction = {-0.384171754F, -0.768343508F, -0.511918187F};
    path.points[14].facingDirection = {-0.384171754F, -0.768343508F, -0.511918187F};
    path.points[14].clearance = 0.600000024F;
    path.points[14].curvature = 1.59199178F;
    path.points[14].recommendedSpeed = 0.792555332F;
    path.points[15].direction = {-0.384171575F, -0.768343151F, -0.511918902F};
    path.points[15].facingDirection = {-0.384171575F, -0.768343151F, -0.511918902F};
    path.points[15].clearance = 0.600000024F;
    path.points[15].curvature = 0.00132512383F;
    path.points[15].recommendedSpeed = 1.0F;
    path.points[16].direction = {-0.384837478F, -0.767797709F, -0.512237012F};
    path.points[16].facingDirection = {-0.384837478F, -0.767797709F, -0.512237012F};
    path.points[16].clearance = 0.600000024F;
    path.points[16].curvature = 0.00375126093F;
    path.points[16].recommendedSpeed = 1.0F;
    path.points[17].direction = {-0.478654653F, -0.821664512F, 0.309446573F};
    path.points[17].facingDirection = {-0.478654653F, -0.821664512F, 0.309446573F};
    path.points[17].clearance = 0.600000024F;
    path.points[17].curvature = 2.98123741F;
    path.points[17].recommendedSpeed = 0.579164207F;
    path.points[18].direction = {-0.479333282F, -0.821268082F, 0.309448451F};
    path.points[18].facingDirection = {-0.479333282F, -0.821268082F, 0.309448451F};
    path.points[18].clearance = 0.600000024F;
    path.points[18].curvature = 0.00246695615F;
    path.points[18].recommendedSpeed = 1.0F;
    path.points[19].direction = {-0.479816735F, -0.820985138F, 0.30945009F};
    path.points[19].facingDirection = {-0.479816735F, -0.820985138F, 0.30945009F};
    path.points[19].clearance = 0.600000024F;
    path.points[19].curvature = 0.0015595943F;
    path.points[19].recommendedSpeed = 1.0F;
    path.points[20].direction = {-0.478654653F, -0.821664512F, 0.309446573F};
    path.points[20].facingDirection = {-0.478654653F, -0.821664512F, 0.309446573F};
    path.points[20].clearance = 0.600000024F;
    path.points[20].curvature = 0.00412337948F;
    path.points[20].recommendedSpeed = 1.0F;
    path.points[21].direction = {-0.479333282F, -0.821268082F, 0.309448451F};
    path.points[21].facingDirection = {-0.479333282F, -0.821268082F, 0.309448451F};
    path.points[21].clearance = 0.799263F;
    path.points[21].curvature = 0.00246695615F;
    path.points[21].recommendedSpeed = 1.0F;
    path.points[22].direction = {-0.475673944F, -0.816547751F, 0.327084094F};
    path.points[22].facingDirection = {-0.475673944F, -0.816547751F, 0.327084094F};
    path.points[22].clearance = 1.11199188F;
    path.points[22].curvature = 0.0593191646F;
    path.points[22].recommendedSpeed = 1.0F;
    path.points[23].direction = {-0.475548029F, -0.816331625F, 0.327806056F};
    path.points[23].facingDirection = {-0.475548029F, -0.816331625F, 0.327806056F};
    path.points[23].clearance = 1.42713165F;
    path.points[23].curvature = 0.00219092984F;
    path.points[23].recommendedSpeed = 1.0F;
    path.points[24].direction = {-0.476219952F, -0.815933883F, 0.327820837F};
    path.points[24].facingDirection = {-0.476219952F, -0.815933883F, 0.327820837F};
    path.points[24].clearance = 1.74235535F;
    path.points[24].curvature = 0.00245093904F;
    path.points[24].recommendedSpeed = 1.0F;
    path.points[25].direction = {-0.476698518F, -0.815649748F, 0.327832252F};
    path.points[25].facingDirection = {-0.476698518F, -0.815649748F, 0.327832252F};
    path.points[25].clearance = 2.05712891F;
    path.points[25].curvature = 0.00154946186F;
    path.points[25].recommendedSpeed = 1.0F;
    path.points[26].direction = {-0.476219803F, -0.815933645F, 0.327821493F};
    path.points[26].facingDirection = {-0.476219803F, -0.815933645F, 0.327821493F};
    path.points[26].clearance = 1.74164581F;
    path.points[26].curvature = 0.00189769513F;
    path.points[26].recommendedSpeed = 1.0F;
    path.points[27].direction = {-0.475548148F, -0.816331863F, 0.32780537F};
    path.points[27].facingDirection = {-0.475548148F, -0.816331863F, 0.32780537F};
    path.points[27].clearance = 1.42687225F;
    path.points[27].curvature = 0.00245093904F;
    path.points[27].recommendedSpeed = 1.0F;
    path.points[28].direction = {-0.461313814F, -0.791896999F, 0.400110871F};
    path.points[28].facingDirection = {-0.461313814F, -0.791896999F, 0.400110871F};
    path.points[28].clearance = 1.11164856F;
    path.points[28].curvature = 0.242617324F;
    path.points[28].recommendedSpeed = 1.0F;
    path.points[29].direction = {-0.442676663F, -0.75846231F, 0.478301406F};
    path.points[29].facingDirection = {-0.442676663F, -0.75846231F, 0.478301406F};
    path.points[29].clearance = 0.996954441F;
    path.points[29].curvature = 0.262474149F;
    path.points[29].recommendedSpeed = 1.0F;
    path.points[30].direction = {-0.435362816F, -0.744922698F, 0.505518854F};
    path.points[30].facingDirection = {-0.435362816F, -0.744922698F, 0.505518854F};
    path.points[30].clearance = 1.33558512F;
    path.points[30].curvature = 0.0914251059F;
    path.points[30].recommendedSpeed = 1.0F;
    path.points[31].direction = {-0.416679502F, -0.715277195F, 0.561031759F};
    path.points[31].facingDirection = {-0.416679502F, -0.715277195F, 0.561031759F};
    path.points[31].clearance = 1.68102121F;
    path.points[31].curvature = 0.186218098F;
    path.points[31].recommendedSpeed = 1.0F;
    path.points[32].direction = {-0.417294592F, -0.714973807F, 0.560961306F};
    path.points[32].facingDirection = {-0.417294592F, -0.714973807F, 0.560961306F};
    path.points[32].clearance = 2.04077768F;
    path.points[32].curvature = 0.00214760285F;
    path.points[32].recommendedSpeed = 1.0F;
    path.points[33].direction = {-0.416679502F, -0.715277195F, 0.561031759F};
    path.points[33].facingDirection = {-0.416679502F, -0.715277195F, 0.561031759F};
    path.points[33].clearance = 2.4000001F;
    path.points[33].curvature = 0.00214760285F;
    path.points[33].recommendedSpeed = 1.0F;
    path.points[34].direction = {-0.416679591F, -0.715277314F, 0.56103152F};
    path.points[34].facingDirection = {-0.416679591F, -0.715277314F, 0.56103152F};
    path.points[34].clearance = 2.04024363F;
    path.points[34].curvature = 0.00135726237F;
    path.points[34].recommendedSpeed = 1.0F;
    path.points[35].direction = {-0.417294592F, -0.714973807F, 0.560961306F};
    path.points[35].facingDirection = {-0.417294592F, -0.714973807F, 0.560961306F};
    path.points[35].clearance = 1.68048716F;
    path.points[35].curvature = 0.00235258136F;
    path.points[35].recommendedSpeed = 1.0F;
    path.points[36].direction = {-0.417732865F, -0.714757204F, 0.560911179F};
    path.points[36].facingDirection = {-0.417732865F, -0.714757204F, 0.560911179F};
    path.points[36].clearance = 1.32126474F;
    path.points[36].curvature = 0.00166292069F;
    path.points[36].recommendedSpeed = 1.0F;
    path.points[37].direction = {-0.417294562F, -0.714973748F, 0.560961425F};
    path.points[37].facingDirection = {-0.417294562F, -0.714973748F, 0.560961425F};
    path.points[37].clearance = 0.961248875F;
    path.points[37].curvature = 0.00166292069F;
    path.points[37].recommendedSpeed = 1.0F;
    path.points[38].direction = {-0.416679591F, -0.715277314F, 0.56103164F};
    path.points[38].facingDirection = {-0.416679591F, -0.715277314F, 0.56103164F};
    path.points[38].clearance = 0.602026463F;
    path.points[38].curvature = 0.00192087446F;
    path.points[38].recommendedSpeed = 1.0F;
    path.points[39].direction = {-0.416679591F, -0.715277314F, 0.561031699F};
    path.points[39].facingDirection = {-0.416679591F, -0.715277314F, 0.561031699F};
    path.points[39].clearance = 0.600000024F;
    path.points[39].curvature = 0.0F;
    path.points[39].recommendedSpeed = 1.0F;
    path.points[40].direction = {-0.390890867F, -0.669734836F, 0.631394923F};
    path.points[40].facingDirection = {-0.390890867F, -0.669734836F, 0.631394923F};
    path.points[40].clearance = 0.843384266F;
    path.points[40].curvature = 0.236051485F;
    path.points[40].recommendedSpeed = 1.0F;
    path.points[41].direction = {-0.382321954F, -0.656298578F, 0.650462985F};
    path.points[41].facingDirection = {-0.382321954F, -0.656298578F, 0.650462985F};
    path.points[41].clearance = 0.600000024F;
    path.points[41].curvature = 0.0640823469F;
    path.points[41].recommendedSpeed = 1.0F;
    path.points[42].direction = {-0.450212181F, -0.770330548F, 0.4515526F};
    path.points[42].facingDirection = {-0.450212181F, -0.770330548F, 0.4515526F};
    path.points[42].clearance = 0.600000024F;
    path.points[42].curvature = 0.660192549F;
    path.points[42].recommendedSpeed = 1.0F;
    path.points[43].direction = {-0.485598207F, -0.832002163F, 0.26826635F};
    path.points[43].facingDirection = {-0.485598207F, -0.832002163F, 0.26826635F};
    path.points[43].clearance = 0.600000024F;
    path.points[43].curvature = 0.612728477F;
    path.points[43].recommendedSpeed = 1.0F;
    path.points[44].direction = {-0.484868497F, -0.83233124F, 0.268565178F};
    path.points[44].facingDirection = {-0.484868497F, -0.83233124F, 0.268565178F};
    path.points[44].clearance = 0.600000024F;
    path.points[44].curvature = 0.00273761665F;
    path.points[44].recommendedSpeed = 1.0F;
    path.points[45].direction = {-0.89442724F, -0.44721362F, 0.000182149219F};
    path.points[45].facingDirection = {-0.89442724F, -0.44721362F, 0.000182149219F};
    path.points[45].clearance = 0.600000024F;
    path.points[45].curvature = 2.37718701F;
    path.points[45].recommendedSpeed = 0.648587108F;
    path.points[46].direction = {-0.89442724F, -0.44721362F, 0.000181882919F};
    path.points[46].facingDirection = {-0.89442724F, -0.44721362F, 0.000181882919F};
    path.points[46].clearance = 0.600000024F;
    path.points[46].curvature = 0.0F;
    path.points[46].recommendedSpeed = 1.0F;
    path.points[47].direction = {-0.894864261F, -0.446338177F, -0.00036510051F};
    path.points[47].facingDirection = {-0.894864261F, -0.446338177F, -0.00036510051F};
    path.points[47].clearance = 0.600000024F;
    path.points[47].curvature = 0.00488519669F;
    path.points[47].recommendedSpeed = 1.0F;
    path.points[48].direction = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[48].facingDirection = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[48].clearance = 0.600000024F;
    path.points[48].curvature = 0.229332834F;
    path.points[48].recommendedSpeed = 1.0F;
    path.points[49].direction = {-0.917536914F, -0.397092402F, 0.0210639741F};
    path.points[49].facingDirection = {-0.917536914F, -0.397092402F, 0.0210639741F};
    path.points[49].clearance = 0.600000024F;
    path.points[49].curvature = 0.00266967807F;
    path.points[49].recommendedSpeed = 1.0F;
    path.points[50].direction = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[50].facingDirection = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[50].clearance = 0.600000024F;
    path.points[50].curvature = 0.00266967807F;
    path.points[50].recommendedSpeed = 1.0F;
    path.points[51].direction = {-0.917536914F, -0.397092402F, 0.0210639741F};
    path.points[51].facingDirection = {-0.917536914F, -0.397092402F, 0.0210639741F};
    path.points[51].clearance = 0.600000024F;
    path.points[51].curvature = 0.00266967807F;
    path.points[51].recommendedSpeed = 1.0F;
    path.points[52].direction = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[52].facingDirection = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[52].clearance = 0.600000024F;
    path.points[52].curvature = 0.00266967807F;
    path.points[52].recommendedSpeed = 1.0F;
    path.points[53].direction = {-0.91817075F, -0.395675808F, 0.0200797021F};
    path.points[53].facingDirection = {-0.91817075F, -0.395675808F, 0.0200797021F};
    path.points[53].clearance = 0.600000024F;
    path.points[53].curvature = 0.00358298514F;
    path.points[53].recommendedSpeed = 1.0F;
    path.points[54].direction = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[54].facingDirection = {-0.917810917F, -0.396480829F, 0.0206387844F};
    path.points[54].clearance = 0.600000024F;
    path.points[54].curvature = 0.00358298514F;
    path.points[54].recommendedSpeed = 1.0F;
    path.points[55].direction = {-0.915520251F, -0.396219611F, -0.0695174932F};
    path.points[55].facingDirection = {-0.915520251F, -0.396219611F, -0.0695174932F};
    path.points[55].clearance = 0.600000024F;
    path.points[55].curvature = 0.311624199F;
    path.points[55].recommendedSpeed = 1.0F;
    path.points[56].direction = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[56].facingDirection = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[56].clearance = 0.600000024F;
    path.points[56].curvature = 1.44961703F;
    path.points[56].recommendedSpeed = 0.830564499F;
    path.points[57].direction = {-0.795803249F, -0.344408393F, -0.49807632F};
    path.points[57].facingDirection = {-0.795803249F, -0.344408393F, -0.49807632F};
    path.points[57].clearance = 0.621396363F;
    path.points[57].curvature = 0.00179358025F;
    path.points[57].recommendedSpeed = 1.0F;
    path.points[58].direction = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[58].facingDirection = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[58].clearance = 0.954564393F;
    path.points[58].curvature = 0.00179358025F;
    path.points[58].recommendedSpeed = 1.0F;
    path.points[59].direction = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[59].facingDirection = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[59].clearance = 0.620885193F;
    path.points[59].curvature = 0.0F;
    path.points[59].recommendedSpeed = 1.0F;
    path.points[60].direction = {-0.795803249F, -0.344408393F, -0.498076349F};
    path.points[60].facingDirection = {-0.795803249F, -0.344408393F, -0.498076349F};
    path.points[60].clearance = 0.600000024F;
    path.points[60].curvature = 0.00179358025F;
    path.points[60].recommendedSpeed = 1.0F;
    path.points[61].direction = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[61].facingDirection = {-0.796055913F, -0.343884438F, -0.498034656F};
    path.points[61].clearance = 0.600000024F;
    path.points[61].curvature = 0.00179358025F;
    path.points[61].recommendedSpeed = 1.0F;
    path.points[62].direction = {-0.796387911F, -0.343194783F, -0.497979641F};
    path.points[62].facingDirection = {-0.796387911F, -0.343194783F, -0.497979641F};
    path.points[62].clearance = 0.600000024F;
    path.points[62].curvature = 0.00207180786F;
    path.points[62].recommendedSpeed = 1.0F;
    path.points[63].direction = {-0.796055913F, -0.343884438F, -0.498034567F};
    path.points[63].facingDirection = {-0.796055913F, -0.343884438F, -0.498034567F};
    path.points[63].clearance = 0.85564208F;
    path.points[63].curvature = 0.00231635151F;
    path.points[63].recommendedSpeed = 1.0F;
    path.points[64].direction = {-0.795803249F, -0.344408393F, -0.498076349F};
    path.points[64].facingDirection = {-0.795803249F, -0.344408393F, -0.498076349F};
    path.points[64].clearance = 1.18932128F;
    path.points[64].curvature = 0.0020710479F;
    path.points[64].recommendedSpeed = 1.0F;
    path.points[65].direction = {-0.796055913F, -0.343884438F, -0.498034567F};
    path.points[65].facingDirection = {-0.796055913F, -0.343884438F, -0.498034567F};
    path.points[65].clearance = 1.52248931F;
    path.points[65].curvature = 0.0020710479F;
    path.points[65].recommendedSpeed = 1.0F;
    path.points[66].direction = {-0.730464578F, -0.316131085F, -0.605378091F};
    path.points[66].facingDirection = {-0.730464578F, -0.316131085F, -0.605378091F};
    path.points[66].clearance = 1.85616851F;
    path.points[66].curvature = 0.37009114F;
    path.points[66].recommendedSpeed = 1.0F;
    path.points[67].direction = {-0.728397429F, -0.316577882F, -0.607631207F};
    path.points[67].facingDirection = {-0.728397429F, -0.316577882F, -0.607631207F};
    path.points[67].clearance = 1.49320006F;
    path.points[67].curvature = 0.00849598367F;
    path.points[67].recommendedSpeed = 1.0F;
    path.points[68].direction = {-0.81770426F, -0.351113468F, -0.45615682F};
    path.points[68].facingDirection = {-0.81770426F, -0.351113468F, -0.45615682F};
    path.points[68].clearance = 1.46114206F;
    path.points[68].curvature = 0.530186415F;
    path.points[68].recommendedSpeed = 1.0F;
    path.points[69].direction = {-0.816508889F, -0.353716642F, -0.456286967F};
    path.points[69].facingDirection = {-0.816508889F, -0.353716642F, -0.456286967F};
    path.points[69].clearance = 1.77403879F;
    path.points[69].curvature = 0.00915918499F;
    path.points[69].recommendedSpeed = 1.0F;
    path.points[70].direction = {-0.816908181F, -0.353004307F, -0.456123799F};
    path.points[70].facingDirection = {-0.816908181F, -0.353004307F, -0.456123799F};
    path.points[70].clearance = 2.08739328F;
    path.points[70].curvature = 0.00270215911F;
    path.points[70].recommendedSpeed = 1.0F;
    path.points[71].direction = {-0.816908181F, -0.353004307F, -0.456123799F};
    path.points[71].facingDirection = {-0.816908181F, -0.353004307F, -0.456123799F};
    path.points[71].clearance = 2.4000001F;
    path.points[71].curvature = 0.0F;
    path.points[71].recommendedSpeed = 1.0F;
    path.length = rgn::pathLength(path);
    path.topology.emplace_back(0, path.points.size() - 1, snapshot);
    return path;
}

} // namespace rgn::test
