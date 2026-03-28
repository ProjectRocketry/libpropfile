enum class PropFlag : uint8_t {
	IsStripped,
	COUNT//needed for R/W
};
using FlagStorage = uint8_t;
template<PropFlag F>
constexpr FlagStorage FLAG =
    static_cast<FlagStorage>(1) << static_cast<uint8_t>(F);
template<PropFlag F>
inline void setFlag(FlagStorage& flags, bool state)
{
    if (state)
        flags |= FLAG<F>;
    else
        flags &= ~FLAG<F>;
}
template<PropFlag F>
inline bool getFlag(FlagStorage flags)
{
    return flags & FLAG<F>;
}