#include <beyond_the_stars/navigation/navigation.h>

#include <cstdint>
#include <cstdlib>
#include <ios>
#include <memory>
#include <sstream>
#include <string>
#include <utility>

int main() {
    using namespace beyond_the_stars;
    const auto volume = Volume::empty({{0.0F, 0.0F, 0.0F}, {4.0F, 4.0F, 4.0F}}, {1.0F, 0.0F, 64});
    if (!volume)
        return EXIT_FAILURE;
    auto chunk = std::make_shared<NavigationChunk>();
    if (!chunk->addVolume(volume.volume))
        return EXIT_FAILURE;
    NavigationWorldArchive archive;
    if (!archive.addChunk({1, 256, std::move(chunk)}))
        return EXIT_FAILURE;
    std::ostringstream output(std::ios::binary | std::ios::out);
    if (!archive.serialize(output))
        return EXIT_FAILURE;
    const std::string valid = output.str();

    for (std::size_t index = 0; index < valid.size(); ++index) {
        std::string mutated = valid;
        mutated[index] = static_cast<char>(static_cast<unsigned char>(mutated[index])
                                           ^ static_cast<unsigned char>(1U << (index % 8U)));
        std::istringstream input(mutated, std::ios::binary | std::ios::in);
        const auto decoded = NavigationWorldArchive::deserialize(input);
        if (decoded && decoded->chunks().size() > 1)
            return EXIT_FAILURE;
    }

    std::uint32_t random = 0xC001D00DU;
    for (std::size_t sample = 0; sample < 1'000; ++sample) {
        random ^= random << 13U;
        random ^= random >> 17U;
        random ^= random << 5U;
        const std::size_t size = random % 2'048U;
        std::string bytes(size, '\0');
        for (char& byte : bytes) {
            random ^= random << 13U;
            random ^= random >> 17U;
            random ^= random << 5U;
            byte = static_cast<char>(random & 0xFFU);
        }
        std::istringstream input(bytes, std::ios::binary | std::ios::in);
        static_cast<void>(NavigationWorldArchive::deserialize(input));
    }
    return EXIT_SUCCESS;
}
