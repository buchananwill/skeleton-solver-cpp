// A `try`, which a build with exceptions off must refuse (foundation decision 35).
int attempt();

int attempt()
{
    try
    {
        return 0;
    }
    catch (...)
    {
        return 1;
    }
}
