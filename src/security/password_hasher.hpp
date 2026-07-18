#include <string>
#include <memory>

class PasswordHasher {
public:
    explicit PasswordHasher(int rounds = 12);

    std::string hash(const std::string& password);

    bool verify(const std::string& password, const std::string& hash);

    int get_rounds() const {
        return rounds_;
    }

    void set_rounds(int rounds) {
        rounds_ = rounds;
    }

private:
    int rounds_;
    std::string generate_salt();
    bool is_valid_bcrypt_hash(const std::string& hash);
};