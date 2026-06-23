#ifndef SOAPY_UDP_COMMON_HPP
#define SOAPY_UDP_COMMON_HPP

#include <thread>
#include <iostream>
#include <cstring>
#include <functional>
#include <memory>
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>

    typedef ULONG nfds_t;
    #define CLOSE_SOCKET(s) closesocket(s)

    inline int poll(struct pollfd* fds, nfds_t nfds, int timeout)
    {
        return WSAPoll(fds, nfds, timeout);
    }
#else
    #include <poll.h>
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>

    #define CLOSE_SOCKET(s) close(s)
#endif

namespace sdr { namespace core {

        constexpr size_t MAX_ETHERNET_MTU = 9600;
        constexpr size_t UDP_DEFAULT_NUM_FRAMES = 1;
        constexpr size_t UDP_DEFAULT_FRAME_SIZE = 1472;
        constexpr size_t UDP_DEFAULT_BUFF_SIZE = 2500000;

        struct UdpSocketInfo {
            int sock_fd;
            std::string addr;
            std::string port;

            UdpSocketInfo(int fd, const std::string& address, const std::string& port)
                    : sock_fd(fd), addr(address), port(port) {}
        };

        // Socket shared pointer type definition
        typedef std::shared_ptr<UdpSocketInfo> socket_sptr;

        // Check if the socket is ready for reading (recv) with timeout
        inline bool wait_for_recv_ready(int sock_fd, int32_t timeout_ms)
        {
            struct pollfd pfd_read;
            pfd_read.fd = sock_fd;
            pfd_read.events = POLLIN;

            return poll(&pfd_read, 1, timeout_ms) > 0;
        }

        // Open UDP socket and connect to the given address and port
        inline socket_sptr open_udp_socket(const std::string& addr, const std::string& port)
        {
            int sock_fd = socket(AF_INET, SOCK_DGRAM, 0);
            if (sock_fd < 0) {
                throw std::runtime_error("Error creating socket");
            }
            int buff_size = 64*1024*1024;
            
            if(setsockopt(sock_fd,SOL_SOCKET,SO_RCVBUF,reinterpret_cast<const char*>(&buff_size),sizeof(buff_size)) < 0){
                perror("setsockopt SO_RCVBUF");
            }

            struct sockaddr_in receiver_endpoint;
            receiver_endpoint.sin_family = AF_INET;
            receiver_endpoint.sin_port = htons(std::stoi(port));
            receiver_endpoint.sin_addr.s_addr = inet_addr(addr.c_str());

            if (connect(sock_fd, (struct sockaddr*)&receiver_endpoint, sizeof(receiver_endpoint)) < 0) {
                CLOSE_SOCKET(sock_fd);
                throw std::runtime_error("Error connecting to server");
            }
            // Create and return a shared pointer to a UdpSocketInfo object
            return std::make_shared<UdpSocketInfo>(sock_fd, addr, port);
        }

        // Receive UDP packet with timeout
        inline size_t recv_udp_packet(int sock_fd, void *mem, size_t frame_size, int32_t timeout_ms)
        {
            ssize_t len;
            // std::cout << "outside if" << std::endl;
            if (wait_for_recv_ready(sock_fd, timeout_ms)) {
                len = recv(sock_fd, (char*)mem, frame_size, 0);
                // std::cout << "recv " << len << std::endl;
                if (len == 0) {
                    throw std::runtime_error("Socket closed");
                }
                if (len < 0) {
                    throw std::runtime_error("Error receiving packet");
                }
                return len;
            }
            return 0;
        }

        // Send UDP packet with retry logic
        inline void send_udp_packet(int sock_fd, void* mem, size_t len)
        {
            while (true) {
                ssize_t ret = send(sock_fd, (const char*)mem, len, 0);
                if (ret == size_t(len))
                    break;
                if (ret == -1 && errno == ENOBUFS) {
                    std::this_thread::sleep_for(std::chrono::microseconds(1));
                    continue; // Retry sending
                }
                if (ret == -1) {
                    throw std::runtime_error("Error sending packet");
                }
            }
        }

        // Get the UDP socket buffer size
        size_t get_udp_socket_buffer_size(int sock_fd, int level, int option)
        {
            size_t option_value;
            socklen_t opt_len = sizeof(option_value);
            if (getsockopt(sock_fd, level, option, reinterpret_cast<char*>(&option_value), &opt_len) < 0) {
                throw std::runtime_error("Error getting socket buffer size");
            }
            return option_value;
        }

        size_t resize_udp_socket_buffer(int sock_fd, size_t num_bytes, int level, int option)
        {
            // 设置套接字选项，调整缓冲区大小
            if (setsockopt(sock_fd, level, option, reinterpret_cast<const char*>(&num_bytes), sizeof(num_bytes)) < 0) {
                throw std::runtime_error("Error setting socket buffer size");
            }

            // 获取并返回实际的缓冲区大小
            return get_udp_socket_buffer_size(sock_fd, level, option);
        }

        // Resize socket buffer with warning
        inline size_t resize_udp_socket_buffer_with_warning(
                std::function<size_t(size_t)> resize_fn,
                const size_t target_size,
                const std::string& name)
        {
            size_t actual_size = 0;
            if (target_size > 0) {
                actual_size = resize_fn(target_size);
            }
            return actual_size;
        }

    }} // namespace sdr::core

#endif // SOAPY_UDP_COMMON_HPP
