#include <string>

class PasswordHasher
{
public:
    PasswordHasher() = default;

    std::string hash(const std::string &password);
    bool verify(const std::string &password, const std::string &hash);

private:
    int rounds = 12;
};
