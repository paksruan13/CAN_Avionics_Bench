#pragma once
#include <cstdint>
#include <map>

struct GapStats { 
    uint64_t received = 0;
    uint64_t lost = 0;
    uint64_t duplicates = 0; 
};

class GapCounter {
    public:
        explicit GapCounter(uint32_t modulus = 256) : modulus_(modulus) {}

        void observe(uint32_t id, uint32_t seq) {
            auto it = states_.find(id);
            if(it == states_.end()) {
                State st;
                st.last = seq;
                st.stats.received = 1;
                states_[id] = st;
                return;
            }
            State &st = it -> second;
            uint32_t delta = (seq + modulus_ - st.last) % modulus_;

            if(delta == 0){
                st.stats.duplicates++;
            } else if (delta > 1) {
                st.stats.lost += delta - 1;
            }
            st.stats.received++;
            st.last = seq;
        }

        GapStats stats(uint32_t id) const {
            auto it = states_.find(id);
            if(it == states_.end()) return GapStats{};
            return it -> second.stats;
        }

    private:
        struct State {
            uint32_t last = 0;
            GapStats stats;
        };

        uint32_t modulus_;
        std::map<uint32_t, State> states_;
};