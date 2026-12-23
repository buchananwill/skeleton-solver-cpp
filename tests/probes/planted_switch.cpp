// A case hidden behind `default`, which only the approved warning sets report (warning decision 14).
enum class colour { red, green, blue };

int pick(colour value);

int pick(colour value)
{
    switch (value)
    {
    case colour::red:
        return 1;
    case colour::green:
        return 2;
    default:
        return 3;
    }
}
