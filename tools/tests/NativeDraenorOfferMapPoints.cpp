#define HARBARON_NATIVE_SUPPORT_ONLY
#include "HarbaronFragmentNative.cpp"
#include "QuestData.h"

namespace
{
struct OfferMarker
{
    uint32 Quest;
    int32 BlobIndex, Page, Floor, Tracking, X, Y;
};

void CheckOfferMarkers()
{
    // These are the existing 7.3.5 offer definitions with coordinates recovered from later captures.
    OfferMarker const markers[]{
        {33135, 0, 946, 0, 804744, 1385, 991},
        {33269, 0, 947, 0, 798420, 1512, 308},
        {33484, 0, 941, 2, 833129, 6581, 5622},
        {33484, 1, 941, 2, 863349, 6585, 5625},
        {33871, 0, 946, 0, 871125, 2716, 1821},
        {33874, 0, 946, 0, 843369, 2413, 1932},
        {33882, 0, 946, 0, 843156, 1843, 3675},
        {33898, 0, 941, 4, 840088, 6672, 6030},
        {34102, 0, 949, 0, 852981, 5428, 2453},
        {34228, 0, 941, 0, 853726, 7793, 5560},
        {34229, 0, 941, 0, 853728, 7795, 5565},
        {34277, 0, 941, 0, 853726, 7793, 5560},
        {34278, 0, 941, 0, 853728, 7795, 5565},
        {34292, 0, 941, 0, 853726, 7793, 5560},
        {34293, 0, 941, 0, 855782, 7678, 6164},
        {34293, 1, 941, 0, 860758, 7679, 6291},
        {34403, 0, 946, 0, 859460, 2421, 2754},
        {34403, 1, 946, 0, 859472, 2532, 2726},
        {34406, 0, 946, 0, 859460, 2421, 2754},
        {34406, 1, 946, 0, 859472, 2532, 2726},
        {34415, 0, 946, 0, 859460, 2421, 2754},
        {34415, 1, 946, 0, 859472, 2532, 2726},
        {34447, 0, 946, 0, 859470, 2421, 2754},
        {34447, 1, 946, 0, 859471, 2532, 2727},
        {34448, 0, 946, 0, 859460, 2421, 2754},
        {34448, 1, 946, 0, 859472, 2532, 2726},
        {34721, 0, 946, 0, 871125, 2716, 1821},
        {34747, 0, 950, 0, 891761, 2670, 5662},
        {34747, 1, 950, 0, 891774, 3154, 4622},
        {34761, 0, 946, 0, 872946, 2429, 2085},
        {34770, 0, 950, 0, 891761, 2670, 5662},
        {34770, 1, 950, 0, 891774, 3154, 4622},
        {34776, 0, 946, 0, 873598, 2320, 2370},
        {34777, 0, 946, 0, 873599, 2397, 2409},
        {35101, 0, 950, 0, 885014, 3266, 6124},
    };
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ WRITE");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_poi AS SELECT * FROM legion_world.quest_poi "
        "WHERE QuestID IN (33135,33269,33484,33871,33874,33882,33898,34102,34228,34229,34277,34278,34292,34293,"
        "34403,34406,34415,34447,34448,34721,34747,34761,34770,34776,34777,35101)");
    WorldDatabase.DirectExecute("CREATE TEMPORARY TABLE quest_poi_points AS SELECT * FROM legion_world.quest_poi_points "
        "WHERE QuestID IN (33135,33269,33484,33871,33874,33882,33898,34102,34228,34229,34277,34278,34292,34293,"
        "34403,34406,34415,34447,34448,34721,34747,34761,34770,34776,34777,35101)");
    WorldDatabase.DirectExecute("SET SESSION TRANSACTION READ ONLY");
    sQuestDataStore->LoadQuestPOI();
    bool const baseline = std::getenv("LEGION_DRAENOR_OFFER_POINTS_BASELINE");
    for (auto const& expected : markers)
    {
        std::string const marker = "Quest " + std::to_string(expected.Quest) + " tracking " + std::to_string(expected.Tracking);
        auto const* blobs = sQuestDataStore->GetQuestPOIVector(expected.Quest);
        Require(blobs, (marker + " did not load from the world database").c_str());
        auto const point = std::find_if(blobs->begin(), blobs->end(), [&expected](QuestPOI const& blob)
        {
            return blob.BlobIndex == expected.BlobIndex && blob.ObjectiveIndex == 32 && blob.MapID == 1116 &&
                blob.WorldMapAreaID == expected.Page && blob.Floor == expected.Floor && blob.SpawnTrackingID == expected.Tracking;
        });
        Require(point != blobs->end(), (marker + " lost its Legion quest-offer definition").c_str());
        if (baseline)
            Require(point->points.empty(), (marker + " was already populated before repair").c_str());
        else
            Require(point->points.size() == 1 && point->points.front().X == expected.X && point->points.front().Y == expected.Y,
                (marker + " did not load its verified offer coordinate").c_str());
    }
    std::cout << (baseline ? "EXPECTED COUNTERFACTUAL all 35 original offer blobs lacked coordinates\n" :
        "PASS production quest POI loader returned all 35 restored offer points with their Legion metadata\n");
}
}

int main(int argc, char** argv)
{
    bool initialized = false;
    int result = EXIT_SUCCESS;
    try
    {
        InitializeDungeon(argc, argv);
        initialized = true;
        CheckOfferMarkers();
    }
    catch (std::exception const& error)
    {
        std::cerr << error.what() << '\n';
        result = EXIT_FAILURE;
    }
    if (initialized)
    {
        CharacterDatabase.Close();
        LoginDatabase.Close();
        WorldDatabase.Close();
        HotfixDatabase.Close();
        MySQL::Library_End();
    }
    return result;
}
