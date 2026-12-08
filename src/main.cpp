#include <sys/mman.h>
#include <sys/stat.h>
#include <print>
#include <fcntl.h>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <unistd.h>
#include <span>
#include <utility>
#include <string.h>
#include <bit>
#include <cstring>
#include "lobs/types.hpp"
#include "lobs/itch_parser.hpp"
#include "lobs/ring_buffer.hpp"
#include "lobs/order_book.hpp" 



class MappedFile{
    public:
        MappedFile(const std::string& path){
            auto _fd = open(path.c_str(), O_RDONLY);
            // Check if the file descriptor is valid
            if(_fd == -1){
                std::print("Failed to open file: {}\n", strerror(errno));
                _buffer = nullptr;
                _size = 0;
                return;
            }
            struct stat buf;
            fstat(_fd, &buf);
            _size = buf.st_size;
            if(_size == 0){
                std::print("File has size 0");
                _buffer = nullptr;
                close(_fd);
                return;
            }
            _buffer = static_cast<uint8_t*>(mmap(nullptr, _size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, _fd, 0));
            
            // Check if the mapping was successful
            if(_buffer == MAP_FAILED){
                std::print("Failed to open file: {}\n", strerror(errno));
                _buffer = nullptr;
            }

            close(_fd);
        }

        MappedFile(const MappedFile&) = delete;
        MappedFile& operator=(const MappedFile&) = delete;

        MappedFile(MappedFile&& other) noexcept
            : _buffer(std::exchange(other._buffer, nullptr)),
            _size(std::exchange(other._size, 0)) {}

        ~MappedFile(){
            if(_buffer != nullptr && _size > 0)
                munmap(const_cast<uint8_t*>(_buffer), _size);
        }   

        auto operator=(MappedFile&& other) noexcept -> MappedFile&;

        [[nodiscard]] const uint8_t* data() const noexcept{
            return _buffer;
        }

        [[nodiscard]] size_t size() const noexcept{
            return _size;
        }

    private:
        const uint8_t* _buffer;
        size_t _size;
};

// This will become the producer thread that will push messages into the ring buffer
void ProducerThread(lob::RingBuffer<lob::NoramlizedOrder, 1024>& ring_buffer){
    MappedFile mapped_file("data.bin");
    if(mapped_file.data() == nullptr){
        std::print("Failed to map file\n");
        return;
    }
    std::span<const uint8_t> buffer{mapped_file.data(), mapped_file.size()};
    
    uint64_t offset = 0;

    lob::ItchParser parser;

    while(offset < mapped_file.size()){
        if(offset + 2 > mapped_file.size()){
            std::println("End of filel...");
            break;
        }
        uint16_t raw_length = 0;
        std::memcpy(&raw_length, &mapped_file.data()[offset], sizeof(raw_length));
        auto message_length = std::byteswap(raw_length);

        // Check if the message length exceeds the remaining buffer size
        if(offset + 2 + message_length > mapped_file.size()){
            std::println("Truncated message at offset {}: expected length {}, but only {} bytes remain", 
                offset, message_length, mapped_file.size() - offset - 2);
            break;
        }

        auto order = parser.parse_message(buffer.subspan(offset + 2, message_length));
        // If the order is valid, push to the ring buffer
        // otherwise just ignore it
        if(order.has_value()){
            // TODO: Push the order into the ring buffer
            auto& o = order.value();
            while(!ring_buffer.try_push(o)){}
        }
        offset += 2 + message_length;
    }

}
int main(){
    /*
    lob::RingBuffer<lob::NoramlizedOrder, 1024> ring_buffer;
    ProducerThread(ring_buffer);
    
    */
    lob::OrderBook book;
    return 0;
}