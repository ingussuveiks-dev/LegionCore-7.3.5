// Used after the native fourth Eruption aura removes the last cover collision.
template <typename MovePlayer>
void CheckFourthCoverReceipt(DungeonPlayer& rider, Creature& blackhand, InstanceScript& script,
    Scenario& scenario, MovePlayer const& move)
{
    Position const witnessPosition = rider.GetPosition();
    Require(rider.GetExactDist(&blackhand) < 45.f && !scenario.IsCompleted(false),
        "The test requires a boarded witness and an unprocessed fourth eruption");

    move(rider, {3718.f, 3114.f, 18.146f, 0.f});
    Require(rider.GetExactDist(&blackhand) > 45.f, "The witness did not leave the finale area");
    script.Update(50);
    Require(!scenario.IsCompleted(false), "Survival credit was issued without an eligible player");

    move(rider, witnessPosition);
    script.Update(50);
    Require(scenario.IsCompleted(false), "The lost final cover event stranded the returned player");
    std::cout << "PASS returning boarded player recovered the fourth cover through native finale credit\n";
}
