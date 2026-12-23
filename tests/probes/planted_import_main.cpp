// An import of a function that the program itself defines, which fails the Windows link (warning decision 15).
__declspec(dllimport) int planted_imported();

int main()
{
    return planted_imported();
}
