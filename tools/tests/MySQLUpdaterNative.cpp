#include "Config.h"
#include "DatabaseEnv.h"
#include "DBUpdater.h"
#include "Log.h"
#include <boost/filesystem/path.hpp>
#include <iostream>

using WorldPool = DatabaseWorkerPool<WorldDatabaseConnection>;
struct ApplyMySQLUpdateTag
{
    using Type = void (*)(WorldPool&, DBUpdater<WorldDatabaseConnection>::Path const&);
    friend Type Access(ApplyMySQLUpdateTag);
};
template<ApplyMySQLUpdateTag::Type Method> struct MySQLUpdaterAccess
{
    friend ApplyMySQLUpdateTag::Type Access(ApplyMySQLUpdateTag) { return Method; }
};
template struct MySQLUpdaterAccess<&DBUpdater<WorldDatabaseConnection>::ApplyFile>;

int main(int argc, char** argv)
{
    if (argc != 3)
        return 2;

    std::string error;
    if (!sConfigMgr->LoadInitial(argv[1], {}, error))
        return 2;

    sLog->Initialize(nullptr);
    WorldDatabase.SetConnectionInfo(sConfigMgr->GetStringDefault("WorldDatabaseInfo", ""), 1, 1);
    if (WorldDatabase.GetConnectionInfo()->database != "fixture_updater" || !DBUpdaterUtil::CheckExecutable())
        return 2;

    try
    {
        Access(ApplyMySQLUpdateTag{})(WorldDatabase, boost::filesystem::path(argv[2]));
        std::cout << "PASS MySQL updater applied the fixture SQL\n";
        return 0;
    }
    catch (UpdateException const& exception)
    {
        std::cerr << exception.what() << '\n';
        return 1;
    }
}
