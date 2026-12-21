// 角色通道映射参考 Dimcirui/ShapeKeySystem。来源和适用范围见 THIRD_PARTY_NOTICES.md。
enum : int { mizukiCloseL=108, mizukiCloseR, mizukiJoyL, mizukiJoyR, mizukiDownL, mizukiDownR };
// These four formulas subtract motion contributed by other keys on the same mesh.
inline int compensatedChannel(int f){
    switch(f){
    case mizukiCloseL: return BlinkL;
    case mizukiCloseR: return BlinkR;
    case mizukiDownL: return BrowDownL;
    case mizukiDownR: return BrowDownR;
    default: return -1;
    }
}
// Mizuki's joy key closes the eye by itself. Upper and lower lid displacements
// together give ~29% for narrow and ~10.5% for lower-up relative to a blink.
// These inputs already include the player's blink setting.
inline constexpr float mizukiHalf=.29f, mizukiSquint=.105f;
inline float mizukiDetail(const FaceValues& s,int side){
    return mizukiHalf*s[HalfL+side]+mizukiSquint*s[SquintL+side];
}
inline float mizukiClosure(const FaceValues& s,int side){
    const float blink=s[BlinkL+side];
    return std::clamp(blink-s[JoyL+side]-mizukiDetail(s,side),0.f,1.f);
}
#include "终末地表情.inc"
inline float formulaValue(int id,const FaceValues& s){
    switch(id){
    case 0: return std::clamp(s[BrowUpL],0.f,1.f);
    case 1: return std::clamp(s[BrowUpR],0.f,1.f);
    case 2: return std::clamp(s[BrowDownL],0.f,1.f);
    case 3: return std::clamp(s[BrowDownR],0.f,1.f);
    case 4: return std::clamp(s[InnerUpL],0.f,1.f);
    case 5: return std::clamp(s[InnerUpR],0.f,1.f);
    case 6: return std::clamp(s[BringL],0.f,1.f);
    case 7: return std::clamp(s[BringR],0.f,1.f);
    case 8: return std::clamp(s[BlinkL],0.f,1.f);
    case 9: return std::clamp(s[BlinkR],0.f,1.f);
    case 10: return std::clamp(s[SquintL],0.f,1.f);
    case 11: return std::clamp(s[SquintR],0.f,1.f);
    case 12: return std::clamp(s[EyeWideL],0.f,1.f);
    case 13: return std::clamp(s[EyeWideR],0.f,1.f);
    case 14: return std::clamp(s[CheekLiftL],0.f,1.f);
    case 15: return std::clamp(s[CheekLiftR],0.f,1.f);
    case 16: return std::clamp(s[Open],0.f,1.f);
    case 17: return std::clamp(((s[FunnelL]*0.5f)+(s[FunnelR]*0.5f)),0.f,1.f);
    case 18: return std::clamp(std::min({1.0f,(s[SmileL]+(s[MinorSmileL]*0.5f))}),0.f,1.f);
    case 19: return std::clamp(std::min({1.0f,(s[SmileR]+(s[MinorSmileR]*0.5f))}),0.f,1.f);
    case 20: return std::clamp(s[FrownL],0.f,1.f);
    case 21: return std::clamp(s[FrownR],0.f,1.f);
    case 22: return std::clamp(s[WideL],0.f,1.f);
    case 23: return std::clamp(s[WideR],0.f,1.f);
    case 24: return std::clamp(s[PuckerL],0.f,1.f);
    case 25: return std::clamp(s[PuckerR],0.f,1.f);
    case 26: return std::clamp(s[PressL],0.f,1.f);
    case 27: return std::clamp(s[PressR],0.f,1.f);
    case 28: return std::clamp(s[LipUp],0.f,1.f);
    case 29: return std::clamp(s[LipDown],0.f,1.f);
    case 30: return std::clamp(((s[EyePitchPosL]*0.5f)+(s[EyePitchPosR]*0.5f)),0.f,1.f);
    case 31: return std::clamp(((s[EyePitchNegL]*0.5f)+(s[EyePitchNegR]*0.5f)),0.f,1.f);
    case 32: return std::clamp(((s[EyeYawPosL]*0.5f)+(s[EyeYawPosR]*0.5f)),0.f,1.f);
    case 33: return std::clamp(((s[EyeYawNegL]*0.5f)+(s[EyeYawNegR]*0.5f)),0.f,1.f);
    case 34: return std::clamp((s[BrowDownL]+(s[BringL]*0.5f)),0.f,1.f);
    case 35: return std::clamp((s[BrowDownR]+(s[BringR]*0.5f)),0.f,1.f);
    case 36: return std::clamp(((s[InnerUpL]*0.5f)+(s[InnerUpR]*0.5f)),0.f,1.f);
    case 37: return std::clamp(s[EyePitchPosL],0.f,1.f);
    case 38: return std::clamp(s[EyePitchNegL],0.f,1.f);
    case 39: return std::clamp(s[EyeYawNegL],0.f,1.f);
    case 40: return std::clamp(s[EyeYawPosL],0.f,1.f);
    case 41: return std::clamp(s[EyePitchPosR],0.f,1.f);
    case 42: return std::clamp(s[EyePitchNegR],0.f,1.f);
    case 43: return std::clamp(s[EyeYawPosR],0.f,1.f);
    case 44: return std::clamp(s[EyeYawNegR],0.f,1.f);
    case 45: return std::clamp(s[SneerL],0.f,1.f);
    case 46: return std::clamp(s[SneerR],0.f,1.f);
    case 47: return std::clamp(((s[PuffL]*0.5f)+(s[PuffR]*0.5f)),0.f,1.f);
    case 48: return std::clamp(s[PuffL],0.f,1.f);
    case 49: return std::clamp(s[PuffR],0.f,1.f);
    case 50: return std::clamp((s[SmileL]+(s[MinorSmileL]*0.5f)),0.f,1.f);
    case 51: return std::clamp((s[SmileR]+(s[MinorSmileR]*0.5f)),0.f,1.f);
    case 52: return std::clamp(s[DimpleL],0.f,1.f);
    case 53: return std::clamp(s[DimpleR],0.f,1.f);
    case 54: return std::clamp(s[UpperLipL],0.f,1.f);
    case 55: return std::clamp(s[UpperLipR],0.f,1.f);
    case 56: return std::clamp(s[LowerLipL],0.f,1.f);
    case 57: return std::clamp(s[LowerLipR],0.f,1.f);
    case 58: return std::clamp(((s[PuckerL]*0.5f)+(s[PuckerR]*0.5f)),0.f,1.f);
    case 59: return std::clamp(s[LipLeft],0.f,1.f);
    case 60: return std::clamp(s[LipRight],0.f,1.f);
    case 61: return std::clamp(s[ChinUp],0.f,1.f);
    case 62: return std::clamp((.5f*(s[RollTopL]+s[RollTopR])),0.f,1.f);
    case 63: return std::clamp((.5f*(s[RollBottomL]+s[RollBottomR])),0.f,1.f);
    case 64: return std::clamp(((s[PressL]*0.5f)+(s[PressR]*0.5f)),0.f,1.f);
    case 65: return std::clamp(((s[BringL]*0.5f)+(s[BringR]*0.5f)),0.f,1.f);
    case 66: return std::clamp(std::min({1.0f,responseCurve(s[BlinkL], 0.0f, 0.8f, 1.0f)}),0.f,1.f);
    case 67: return std::clamp(std::min({1.0f,responseCurve(s[BlinkR], 0.0f, 0.8f, 1.0f)}),0.f,1.f);
    case 68: return std::clamp(std::min({1.0f,responseCurve(s[Open], 0.002f, 0.5f, 1.0f)}),0.f,1.f);
    case 69: return std::clamp(((s[FrownL]*0.5f)+(s[FrownR]*0.5f)),0.f,1.f);
    case 70: return std::clamp(((s[SneerL]*0.5f)+(s[SneerR]*0.5f)),0.f,1.f);
    case 71: return std::clamp(((s[UpperLipL]*0.2f)+(s[UpperLipR]*0.2f)),0.f,1.f);
    case 72: return std::clamp(((s[LowerLipL]*0.2f)+(s[LowerLipR]*0.2f)),0.f,1.f);
    case 73: return std::clamp((.5f*(s[CheekInL]+s[CheekInR])),0.f,1.f);
    case 74: return std::clamp(std::max({(.5f*(s[RollTopL]+s[RollTopR])),(.5f*(s[RollBottomL]+s[RollBottomR]))}),0.f,1.f);
    case 75: return std::clamp(((s[CheekLiftL]*0.5f)+(s[CheekLiftR]*0.5f)),0.f,1.f);
    case 76: return std::clamp(((s[WideL]*0.5f)+(s[WideR]*0.5f)),0.f,1.f);
    case 77: return std::clamp(std::min({1.0f,((s[SmileL]*0.5f)+(s[SmileR]*0.5f)+(s[MinorSmileL]*0.25f)+(s[MinorSmileR]*0.25f))}),0.f,1.f);
    case 78: return std::clamp(std::max({((s[BrowUpL]*0.5f)+(s[BrowUpR]*0.5f)),((s[BrowUpL]*0.5f)+(s[BrowUpR]*0.5f))}),0.f,1.f);
    case 79: return std::clamp(std::max({((s[BrowDownL]*0.5f)+(s[BrowDownR]*0.5f)),((s[BrowDownL]*0.5f)+(s[BrowDownR]*0.5f))}),0.f,1.f);
    case 80: return std::clamp(std::max({((s[BringL]*0.5f)+(s[BringR]*0.5f)),((s[InnerDownL]*0.5f)+(s[InnerDownR]*0.5f))}),0.f,1.f);
    case 81: return std::clamp(std::max({s[BlinkL],s[BlinkL]}),0.f,1.f);
    case 82: return std::clamp(std::max({s[BlinkR],s[BlinkR]}),0.f,1.f);
    case 83: return std::clamp(std::max({s[EyeWideL],s[EyeWideL]}),0.f,1.f);
    case 84: return std::clamp(std::max({s[EyeWideR],s[EyeWideR]}),0.f,1.f);
    case 85: return std::clamp(std::max({s[CheekLiftL],s[CheekLiftL]}),0.f,1.f);
    case 86: return std::clamp(std::max({s[CheekLiftR],s[CheekLiftR]}),0.f,1.f);
    case 87: return std::clamp(std::max({s[Open],s[Open],(.5f*(s[LowerLipL]+s[LowerLipR]))}),0.f,1.f);
    case 88: return std::clamp(std::max({std::min({1.0f,(s[SmileL]+(s[MinorSmileL]*0.5f))}),s[SmileL]}),0.f,1.f);
    case 89: return std::clamp(std::max({std::min({1.0f,(s[SmileR]+(s[MinorSmileR]*0.5f))}),s[SmileR]}),0.f,1.f);
    case 90: return std::clamp(std::max({((s[FrownL]*0.5f)+(s[FrownR]*0.5f)),((s[FrownL]*0.5f)+(s[FrownR]*0.5f))}),0.f,1.f);
    case 91: return std::clamp(std::max({((s[WideL]*0.5f)+(s[WideR]*0.5f)),((s[WideL]*0.5f)+(s[WideR]*0.5f))}),0.f,1.f);
    case 92: return std::clamp((s[LidLiftL]*s[SmileL]*(1.0f-std::max({s[BlinkL],s[BlinkL]}))),0.f,1.f);
    case 93: return std::clamp((s[LidLiftR]*s[SmileR]*(1.0f-std::max({s[BlinkR],s[BlinkR]}))),0.f,1.f);
    case 94: return std::clamp(responseCurve(((s[WideL]*0.5f)+(s[WideR]*0.5f)), 0.6f, 1.0f, 0.5f),0.f,1.f);
    case 95: return std::clamp(((s[BlinkL]*0.5f)+(s[BlinkR]*0.5f)),0.f,1.f);
    case 96: return std::clamp(((s[EyeWideL]*0.5f)+(s[EyeWideR]*0.5f)),0.f,1.f);
    case 97: return std::clamp((((s[SquintL]*0.5f)+(s[SquintR]*0.5f))*(1.0f-((s[BlinkL]*0.5f)+(s[BlinkR]*0.5f)))),0.f,1.f);
    case 98: return std::clamp((((s[CheekLiftL]*0.5f)+(s[CheekLiftR]*0.5f))*(1.0f-((s[BlinkL]*0.5f)+(s[BlinkR]*0.5f)))),0.f,1.f);
    case 99: return std::clamp(std::max({s[SmileL],s[SmileR]}),0.f,1.f);
    case 100: return std::clamp(s[SmileL],0.f,1.f);
    case 101: return std::clamp(s[SmileR],0.f,1.f);
    case 102: return std::clamp(std::max({s[FrownL],s[FrownR]}),0.f,1.f);
    case 103: return std::clamp(((s[UpperLipL]*0.5f)+(s[UpperLipR]*0.5f)),0.f,1.f);
    case 104: return std::clamp(((s[LowerLipL]*0.5f)+(s[LowerLipR]*0.5f)),0.f,1.f);
    case 105: return std::clamp(((s[BrowUpL]*0.5f)+(s[BrowUpR]*0.5f)),0.f,1.f);
    case 106: return std::clamp(((s[BrowDownL]*0.5f)+(s[BrowDownR]*0.5f)),0.f,1.f);
    case 107: return std::clamp(((s[SquintL]*0.5f)+(s[SquintR]*0.5f)),0.f,1.f);
    case mizukiCloseL: case mizukiCloseR: return mizukiClosure(s,id-mizukiCloseL);
    case mizukiJoyL: case mizukiJoyR: {
        const int side=id-mizukiJoyL;
        return std::min(s[BlinkL+side],s[JoyL+side]);
    }
    // Anger already lowers the inner brow by ~9 mm, down alone by ~11 mm.
    case mizukiDownL: case mizukiDownR: {
        const int side=id-mizukiDownL;
        return s[BrowDownL+side]*(1.f-.85f*s[BringL+side]);
    }
    default: return endfieldValue(id,s);
    }
}
inline bool formulaReady(int id,const FaceMask& ok){
    switch(id){
    case 0: return ok[BrowUpL];
    case 1: return ok[BrowUpR];
    case 2: return ok[BrowDownL];
    case 3: return ok[BrowDownR];
    case 4: return ok[InnerUpL];
    case 5: return ok[InnerUpR];
    case 6: return ok[BringL];
    case 7: return ok[BringR];
    case 8: return ok[BlinkL];
    case 9: return ok[BlinkR];
    case 10: return ok[SquintL];
    case 11: return ok[SquintR];
    case 12: return ok[EyeWideL];
    case 13: return ok[EyeWideR];
    case 14: return ok[CheekLiftL];
    case 15: return ok[CheekLiftR];
    case 16: return ok[Open];
    case 17: return ok[FunnelL]||ok[FunnelR];
    case 18: return ok[MinorSmileL]||ok[SmileL];
    case 19: return ok[MinorSmileR]||ok[SmileR];
    case 20: return ok[FrownL];
    case 21: return ok[FrownR];
    case 22: return ok[WideL];
    case 23: return ok[WideR];
    case 24: return ok[PuckerL];
    case 25: return ok[PuckerR];
    case 26: return ok[PressL];
    case 27: return ok[PressR];
    case 28: return ok[LipUp];
    case 29: return ok[LipDown];
    case 30: return ok[EyePitchPosL]||ok[EyePitchPosR];
    case 31: return ok[EyePitchNegL]||ok[EyePitchNegR];
    case 32: return ok[EyeYawPosL]||ok[EyeYawPosR];
    case 33: return ok[EyeYawNegL]||ok[EyeYawNegR];
    case 34: return ok[BringL]||ok[BrowDownL];
    case 35: return ok[BringR]||ok[BrowDownR];
    case 36: return ok[InnerUpL]||ok[InnerUpR];
    case 37: return ok[EyePitchPosL];
    case 38: return ok[EyePitchNegL];
    case 39: return ok[EyeYawNegL];
    case 40: return ok[EyeYawPosL];
    case 41: return ok[EyePitchPosR];
    case 42: return ok[EyePitchNegR];
    case 43: return ok[EyeYawPosR];
    case 44: return ok[EyeYawNegR];
    case 45: return ok[SneerL];
    case 46: return ok[SneerR];
    case 47: return ok[PuffL]||ok[PuffR];
    case 48: return ok[PuffL];
    case 49: return ok[PuffR];
    case 50: return ok[MinorSmileL]||ok[SmileL];
    case 51: return ok[MinorSmileR]||ok[SmileR];
    case 52: return ok[DimpleL];
    case 53: return ok[DimpleR];
    case 54: return ok[UpperLipL];
    case 55: return ok[UpperLipR];
    case 56: return ok[LowerLipL];
    case 57: return ok[LowerLipR];
    case 58: return ok[PuckerL]||ok[PuckerR];
    case 59: return ok[LipLeft];
    case 60: return ok[LipRight];
    case 61: return ok[ChinUp];
    case 62: return ok[RollTopL]||ok[RollTopR];
    case 63: return ok[RollBottomL]||ok[RollBottomR];
    case 64: return ok[PressL]||ok[PressR];
    case 65: return ok[BringL]||ok[BringR];
    case 66: return ok[BlinkL];
    case 67: return ok[BlinkR];
    case 68: return ok[Open];
    case 69: return ok[FrownL]||ok[FrownR];
    case 70: return ok[SneerL]||ok[SneerR];
    case 71: return ok[UpperLipL]||ok[UpperLipR];
    case 72: return ok[LowerLipL]||ok[LowerLipR];
    case 73: return ok[CheekInL]||ok[CheekInR];
    case 74: return ok[RollBottomL]||ok[RollBottomR]||ok[RollTopL]||ok[RollTopR];
    case 75: return ok[CheekLiftL]||ok[CheekLiftR];
    case 76: return ok[WideL]||ok[WideR];
    case 77: return ok[MinorSmileL]||ok[MinorSmileR]||ok[SmileL]||ok[SmileR];
    case 78: return ok[BrowUpL]||ok[BrowUpR];
    case 79: return ok[BrowDownL]||ok[BrowDownR];
    case 80: return ok[BringL]||ok[BringR]||ok[InnerDownL]||ok[InnerDownR];
    case 81: return ok[BlinkL];
    case 82: return ok[BlinkR];
    case 83: return ok[EyeWideL];
    case 84: return ok[EyeWideR];
    case 85: return ok[CheekLiftL];
    case 86: return ok[CheekLiftR];
    case 87: return ok[LowerLipL]||ok[LowerLipR]||ok[Open];
    case 88: return ok[MinorSmileL]||ok[SmileL];
    case 89: return ok[MinorSmileR]||ok[SmileR];
    case 90: return ok[FrownL]||ok[FrownR];
    case 91: return ok[WideL]||ok[WideR];
    case 92: return ok[BlinkL]||ok[LidLiftL]||ok[SmileL];
    case 93: return ok[BlinkR]||ok[LidLiftR]||ok[SmileR];
    case 94: return ok[WideL]||ok[WideR];
    case 95: return ok[BlinkL]||ok[BlinkR];
    case 96: return ok[EyeWideL]||ok[EyeWideR];
    case 97: return ok[BlinkL]||ok[BlinkR]||ok[SquintL]||ok[SquintR];
    case 98: return ok[BlinkL]||ok[BlinkR]||ok[CheekLiftL]||ok[CheekLiftR];
    case 99: return ok[SmileL]||ok[SmileR];
    case 100: return ok[SmileL];
    case 101: return ok[SmileR];
    case 102: return ok[FrownL]||ok[FrownR];
    case 103: return ok[UpperLipL]||ok[UpperLipR];
    case 104: return ok[LowerLipL]||ok[LowerLipR];
    case 105: return ok[BrowUpL]||ok[BrowUpR];
    case 106: return ok[BrowDownL]||ok[BrowDownR];
    case 107: return ok[SquintL]||ok[SquintR];
    case mizukiCloseL: case mizukiCloseR: return ok[compensatedChannel(id)];
    case mizukiJoyL: case mizukiJoyR: return ok[BlinkL+(id-mizukiJoyL)]&&ok[JoyL+(id-mizukiJoyL)];
    case mizukiDownL: case mizukiDownR: return ok[compensatedChannel(id)];
    default: return endfieldReady(id,ok);
    }
}
inline constexpr Rule rules[]={
    {"shinano", "eyebrow_up_L", "brow", -1, LiftL},
    {"shinano", "eyebrow_up_R", "brow", -1, LiftR},
    {"shinano", "eyebrow_down_L", "brow", -1, BrowDownL},
    {"shinano", "eyebrow_down_R", "brow", -1, BrowDownR},
    {"shinano", "eyebrow_sad1_L", "brow", -1, InnerUpL},
    {"shinano", "eyebrow_sad1_R", "brow", -1, InnerUpR},
    {"shinano", "eyebrow_angry1_L", "brow", -1, BringL},
    {"shinano", "eyebrow_angry1_R", "brow", -1, BringR},
    {"shinano", "eyebrow_surprised_L", "brow", -1, BrowSurpL},
    {"shinano", "eyebrow_surprised_R", "brow", -1, BrowSurpR},
    {"shinano", "eye_close_L", "eye", -1, ShutL},
    {"shinano", "eye_close_R", "eye", -1, ShutR},
    {"shinano", "eye_zitome1_L", "eye", -1, SquintL},
    {"shinano", "eye_zitome1_R", "eye", -1, SquintR},
    {"shinano", "eye_surprise_L", "eye", -1, EyeWideL},
    {"shinano", "eye_surprise_R", "eye", -1, EyeWideR},
    {"shinano", "eye_joy_L", "eye", -1, JoyL},
    {"shinano", "eye_joy_R", "eye", -1, JoyR},
    {"shinano", "eye_halfclose_L", "eye", -1, HalfL},
    {"shinano", "eye_halfclose_R", "eye", -1, HalfR},
    {"shinano", "eye_look_up", "gaze", -1, GazeUp},
    {"shinano", "eye_look_down", "gaze", -1, GazeDown},
    {"shinano", "eye_look_right", "gaze", -1, GazeRight},
    {"shinano", "eye_look_left", "gaze", -1, GazeLeft},
    {"shinano", "other_pout_L", "nose_cheek", -1, PuffL},
    {"shinano", "other_pout_R", "nose_cheek", -1, PuffR},
    {"shinano", "mouth_a1", "mouth", -1, A},
    {"shinano", "mouth_u1", "mouth", -1, U},
    {"shinano", "mouth_o1", "mouth", -1, O},
    {"shinano", "mouth_i1", "mouth", -1, IShape},
    {"shinano", "mouth_e1", "mouth", -1, E},
    {"shinano", "mouth_smile_L", "mouth", -1, SmileL},
    {"shinano", "mouth_smile_R", "mouth", -1, SmileR},
    {"shinano", "mouth_sad_L", "mouth", -1, FrownL},
    {"shinano", "mouth_sad_R", "mouth", -1, FrownR},
    {"shinano", "mouth_wide_L", "mouth", -1, StretchL},
    {"shinano", "mouth_wide_R", "mouth", -1, StretchR},
    {"shinano", "mouth_narrow_L", "mouth", -1, PurseL},
    {"shinano", "mouth_narrow_R", "mouth", -1, PurseR},
    {"shinano", "mouth_straight_L", "mouth", -1, PressL},
    {"shinano", "mouth_straight_R", "mouth", -1, PressR},
    {"shinano", "tongue_pero", "tongue", -1, TongueCue},
    {"airi", "eyebrow_up_1_L", "brow", 0, -1},
    {"airi", "eyebrow_up_1_R", "brow", 1, -1},
    {"airi", "eyebrow_down_1_L", "brow", 2, -1},
    {"airi", "eyebrow_down_1_R", "brow", 3, -1},
    {"airi", "eyebrow_tare_L", "brow", 4, -1},
    {"airi", "eyebrow_tare_R", "brow", 5, -1},
    {"airi", "eyebrow_angry_1_L", "brow", 6, -1},
    {"airi", "eyebrow_angry_1_R", "brow", 7, -1},
    {"airi", "eye_mabataki_L", "eye", 8, -1},
    {"airi", "eye_mabataki_R", "eye", 9, -1},
    {"airi", "eye_zitome_1_L", "eye", 10, -1},
    {"airi", "eye_zitome_1_R", "eye", 11, -1},
    {"airi", "eye_bikkuri_L", "eye", 12, -1},
    {"airi", "eye_bikkuri_R", "eye", 13, -1},
    {"airi", "eye_under_up_1_L", "eye", 14, -1},
    {"airi", "eye_under_up_1_R", "eye", 15, -1},
    {"airi", "mouth_a_1", "mouth", 16, -1},
    {"airi", "mouth_u_1", "mouth", 17, -1},
    {"airi", "mouth_smile_1_L", "mouth", 18, -1},
    {"airi", "mouth_smile_1_R", "mouth", 19, -1},
    {"airi", "mouth_sad_1_L", "mouth", 20, -1},
    {"airi", "mouth_sad_1_R", "mouth", 21, -1},
    {"airi", "mouth_wide_L", "mouth", 22, -1},
    {"airi", "mouth_wide_R", "mouth", 23, -1},
    {"airi", "mouth_narrow_L", "mouth", 24, -1},
    {"airi", "mouth_narrow_R", "mouth", 25, -1},
    {"airi", "mouth_H_L", "mouth", 26, -1},
    {"airi", "mouth_H_R", "mouth", 27, -1},
    {"airi", "mouth_up", "mouth", 28, -1},
    {"airi", "mouth_down", "mouth", 29, -1},
    {"airi", "eye_up", "gaze", 30, -1},
    {"airi", "eye_down", "gaze", 31, -1},
    {"airi", "eye_look_L", "gaze", 32, -1},
    {"airi", "eye_look_R", "gaze", 33, -1},
    {"arkit", "browDownLeft", "brow", 34, -1},
    {"arkit", "browDownRight", "brow", 35, -1},
    {"arkit", "browInnerUp", "brow", 36, -1},
    {"arkit", "BrowInnerUpLeft", "brow", 4, -1},
    {"arkit", "BrowInnerUpRight", "brow", 5, -1},
    {"arkit", "browOuterUpLeft", "brow", 0, -1},
    {"arkit", "browOuterUpRight", "brow", 1, -1},
    {"arkit", "eyeBlinkLeft", "eye", 8, -1},
    {"arkit", "eyeBlinkRight", "eye", 9, -1},
    {"arkit", "eyeWideLeft", "eye", 12, -1},
    {"arkit", "eyeWideRight", "eye", 13, -1},
    {"arkit", "eyeSquintLeft", "eye", 10, -1},
    {"arkit", "eyeSquintRight", "eye", 11, -1},
    {"arkit", "eyeLookUpLeft", "gaze", 37, -1},
    {"arkit", "eyeLookDownLeft", "gaze", 38, -1},
    {"arkit", "eyeLookInLeft", "gaze", 39, -1},
    {"arkit", "eyeLookOutLeft", "gaze", 40, -1},
    {"arkit", "eyeLookUpRight", "gaze", 41, -1},
    {"arkit", "eyeLookDownRight", "gaze", 42, -1},
    {"arkit", "eyeLookInRight", "gaze", 43, -1},
    {"arkit", "eyeLookOutRight", "gaze", 44, -1},
    {"arkit", "LookUpLeft", "gaze", 37, -1},
    {"arkit", "LookDownLeft", "gaze", 38, -1},
    {"arkit", "LookInLeft", "gaze", 39, -1},
    {"arkit", "LookOutLeft", "gaze", 40, -1},
    {"arkit", "LookUpRight", "gaze", 41, -1},
    {"arkit", "LookDownRight", "gaze", 42, -1},
    {"arkit", "LookInRight", "gaze", 43, -1},
    {"arkit", "LookOutRight", "gaze", 44, -1},
    {"arkit", "noseSneerLeft", "nose_cheek", 45, -1},
    {"arkit", "noseSneerRight", "nose_cheek", 46, -1},
    {"arkit", "cheekSquintLeft", "nose_cheek", 14, -1},
    {"arkit", "cheekSquintRight", "nose_cheek", 15, -1},
    {"arkit", "cheekPuff", "nose_cheek", 47, -1},
    {"arkit", "CheekPuffLeft", "nose_cheek", 48, -1},
    {"arkit", "CheekPuffRight", "nose_cheek", 49, -1},
    {"arkit", "mouthSmileLeft", "mouth", 50, -1},
    {"arkit", "mouthSmileRight", "mouth", 51, -1},
    {"arkit", "mouthFrownLeft", "mouth", 20, -1},
    {"arkit", "mouthFrownRight", "mouth", 21, -1},
    {"arkit", "mouthDimpleLeft", "mouth", 52, -1},
    {"arkit", "mouthDimpleRight", "mouth", 53, -1},
    {"arkit", "mouthStretchLeft", "mouth", 22, -1},
    {"arkit", "mouthStretchRight", "mouth", 23, -1},
    {"arkit", "mouthPressLeft", "mouth", 26, -1},
    {"arkit", "mouthPressRight", "mouth", 27, -1},
    {"arkit", "mouthUpperUpLeft", "mouth", 54, -1},
    {"arkit", "mouthUpperUpRight", "mouth", 55, -1},
    {"arkit", "mouthLowerDownLeft", "mouth", 56, -1},
    {"arkit", "mouthLowerDownRight", "mouth", 57, -1},
    {"arkit", "mouthFunnel", "mouth", 17, -1},
    {"arkit", "mouthPucker", "mouth", 58, -1},
    {"arkit", "mouthLeft", "mouth", 59, -1},
    {"arkit", "mouthRight", "mouth", 60, -1},
    {"arkit", "mouthShrugUpper", "mouth", 28, -1},
    {"arkit", "mouthShrugLower", "mouth", 61, -1},
    {"arkit", "mouthRollUpper", "mouth", 62, -1},
    {"arkit", "mouthRollLower", "mouth", 63, -1},
    {"arkit", "mouthClose", "mouth", 64, -1},
    {"arkit", "jawOpen", "jaw", 16, -1},
    {"arkit", "jawForward", "jaw", -1, -1},
    {"arkit", "jawLeft", "jaw", -1, -1},
    {"arkit", "jawRight", "jaw", -1, -1},
    {"arkit", "tongueOut", "tongue", -1, TongueCue},
    {"chocolat", "eyebrow_outer_up_L", "brow", 0, -1},
    {"chocolat", "eyebrow_outer_up_R", "brow", 1, -1},
    {"chocolat", "eyebrow_down_L", "brow", 2, -1},
    {"chocolat", "eyebrow_down_R", "brow", 3, -1},
    {"chocolat", "eyebrow_inner_up_L", "brow", 4, -1},
    {"chocolat", "eyebrow_inner_up_R", "brow", 5, -1},
    {"chocolat", "eyebrow_angry_1_L", "brow", 6, -1},
    {"chocolat", "eyebrow_angry_1_R", "brow", 7, -1},
    {"chocolat", "eye_blink_1_L", "eye", 8, -1},
    {"chocolat", "eye_blink_1_R", "eye", 9, -1},
    {"chocolat", "jitome_1_L", "eye", 10, -1},
    {"chocolat", "jitome_1_R", "eye", 11, -1},
    {"chocolat", "eye_surprise_L", "eye", 12, -1},
    {"chocolat", "eye_surprise_R", "eye", 13, -1},
    {"chocolat", "lower_eyelid_up_1_L", "eye", 14, -1},
    {"chocolat", "lower_eyelid_up_1_R", "eye", 15, -1},
    {"chocolat", "Option_cheek_puku-_L", "nose_cheek", 48, -1},
    {"chocolat", "Option_cheek_puku-_R", "nose_cheek", 49, -1},
    {"chocolat", "mouth_A_1", "mouth", 16, -1},
    {"chocolat", "mouth_U_1", "mouth", 17, -1},
    {"chocolat", "mouth_smile_1_L", "mouth", 18, -1},
    {"chocolat", "mouth_smile_1_R", "mouth", 19, -1},
    {"chocolat", "mouth_angry_1_L", "mouth", 20, -1},
    {"chocolat", "mouth_angry_1_R", "mouth", 21, -1},
    {"chocolat", "mouth_wide_L", "mouth", 22, -1},
    {"chocolat", "mouth_wide_R", "mouth", 23, -1},
    {"chocolat", "mouth_narrow_L", "mouth", 24, -1},
    {"chocolat", "mouth_narrow_R", "mouth", 25, -1},
    {"chocolat", "mouth_position_L", "mouth", 59, -1},
    {"chocolat", "mouth_position_R", "mouth", 60, -1},
    {"chocolat", "mouth_up", "mouth", 28, -1},
    {"chocolat", "mouth_down", "mouth", 29, -1},
    {"chocolat", "eye_look_up_1", "gaze", 30, -1},
    {"chocolat", "eye_look_down", "gaze", 31, -1},
    {"chocolat", "eye_look_L", "gaze", 32, -1},
    {"chocolat", "eye_look_R", "gaze", 33, -1},
    {"eku", "eyebrow_up_L", "brow", 0, -1},
    {"eku", "eyebrow_up_R", "brow", 1, -1},
    {"eku", "eyebrow_down_L", "brow", 2, -1},
    {"eku", "eyebrow_down_R", "brow", 3, -1},
    {"eku", "eyebrow_sad_L", "brow", 4, -1},
    {"eku", "eyebrow_sad_R", "brow", 5, -1},
    {"eku", "eyebrow_close", "brow", 65, -1},
    {"eku", "eye_wink_2_L", "eye", 66, -1},
    {"eku", "eye_wink_2_R", "eye", 67, -1},
    {"eku", "eye_jito_1_L", "eye", 10, -1},
    {"eku", "eye_jito_1_R", "eye", 11, -1},
    {"eku", "eye_surprised_L", "eye", 12, -1},
    {"eku", "eye_surprised_R", "eye", 13, -1},
    {"eku", "lower_eyelid_up_1_L", "eye", 14, -1},
    {"eku", "lower_eyelid_up_1_R", "eye", 15, -1},
    {"eku", "eye_look_up", "gaze", 30, -1},
    {"eku", "eye_look_down", "gaze", 31, -1},
    {"eku", "eye_look_right", "gaze", 33, -1},
    {"eku", "eye_look_left", "gaze", 32, -1},
    {"eku", "face_cheek_puku_L", "nose_cheek", 48, -1},
    {"eku", "face_cheek_puku_R", "nose_cheek", 49, -1},
    {"eku", "vrc.v_aa", "mouth", 68, -1},
    {"eku", "mouth_u_1", "mouth", 17, -1},
    {"eku", "mouth_niya_3_L", "mouth", 18, -1},
    {"eku", "mouth_niya_3_R", "mouth", 19, -1},
    {"eku", "mouth_angry", "mouth", 69, -1},
    {"eku", "mouth_wide_L", "mouth", 22, -1},
    {"eku", "mouth_wide_R", "mouth", 23, -1},
    {"eku", "mouth_narrow_L", "mouth", 24, -1},
    {"eku", "mouth_narrow_R", "mouth", 25, -1},
    {"eku", "face_nose_up", "nose_cheek", 70, -1},
    {"eku", "vrc.v_ch", "mouth", 71, -1},
    {"eku", "mouth_H_narrow_L", "mouth", 52, -1},
    {"eku", "mouth_H_narrow_R", "mouth", 53, -1},
    {"eku", "vrc.v_rr", "mouth", 72, -1},
    {"eku", "mouth_H_L", "mouth", 26, -1},
    {"eku", "mouth_H_R", "mouth", 27, -1},
    {"eku", "mouth_niya_2_L", "mouth", 59, -1},
    {"eku", "mouth_niya_2_R", "mouth", 60, -1},
    {"eku", "face_mouth_up", "mouth", 28, -1},
    {"eku", "face_mouth_down", "mouth", 29, -1},
    {"eku", "face_jaw_short", "mouth", 61, -1},
    {"eku", "face_cheek_narrow", "nose_cheek", 73, -1},
    {"eku", "face_mouth_back", "mouth", 74, -1},
    {"eku", "vrc.v_pp", "mouth", 64, -1},
    {"kaguya", "brow_up_L", "brow", 0, -1},
    {"kaguya", "brow_up_R", "brow", 1, -1},
    {"kaguya", "brow_down_L", "brow", 2, -1},
    {"kaguya", "brow_down_R", "brow", 3, -1},
    {"kaguya", "brow_tare_L", "brow", 4, -1},
    {"kaguya", "brow_tare_R", "brow", 5, -1},
    {"kaguya", "brow_angry_L", "brow", 6, -1},
    {"kaguya", "brow_angry_R", "brow", 7, -1},
    {"kaguya", "blink_L", "eye", 8, -1},
    {"kaguya", "blink_R", "eye", 9, -1},
    {"kaguya", "zito_L", "eye", 10, -1},
    {"kaguya", "zito_R", "eye", 11, -1},
    {"kaguya", "open_L", "eye", 12, -1},
    {"kaguya", "open_R", "eye", 13, -1},
    {"kaguya", "eyelid_lower_up", "eye", 75, -1},
    {"kaguya", "Cheek_puku", "nose_cheek", 47, -1},
    {"kaguya", "m_a", "mouth", 16, -1},
    {"kaguya", "m_u", "mouth", 17, -1},
    {"kaguya", "mouth_smile_L", "mouth", 18, -1},
    {"kaguya", "mouth_smile_R", "mouth", 19, -1},
    {"kaguya", "mouth_sad_L", "mouth", 20, -1},
    {"kaguya", "mouth_sad_R", "mouth", 21, -1},
    {"kaguya", "mouth_wide_L", "mouth", 22, -1},
    {"kaguya", "mouth_wide_R", "mouth", 23, -1},
    {"kaguya", "mouth_narrow_L", "mouth", 24, -1},
    {"kaguya", "mouth_narrow_R", "mouth", 25, -1},
    {"kaguya", "mouth_L", "mouth", 59, -1},
    {"kaguya", "mouth_R", "mouth", 60, -1},
    {"kaguya", "mouth_up", "mouth", 28, -1},
    {"kaguya", "mouth_down", "mouth", 29, -1},
    {"kaguya", "Iris_up_L", "gaze", 37, -1},
    {"kaguya", "Iris_up_R", "gaze", 41, -1},
    {"kaguya", "Iris_down_L", "gaze", 38, -1},
    {"kaguya", "Iris_down_R", "gaze", 42, -1},
    {"kaguya", "Iris_L", "gaze", 32, -1},
    {"kaguya", "Iris_R", "gaze", 33, -1},
    {"karin", "mayu_up_L", "brow", 0, -1},
    {"karin", "mayu_up_R", "brow", 1, -1},
    {"karin", "mayu_down_L", "brow", 2, -1},
    {"karin", "mayu_down_R", "brow", 3, -1},
    {"karin", "mayu_sad_1_L", "brow", 4, -1},
    {"karin", "mayu_sad_1_R", "brow", 5, -1},
    {"karin", "mayu_angry_1_L", "brow", 6, -1},
    {"karin", "mayu_angry_1_R", "brow", 7, -1},
    {"karin", "blink_L", "eye", 8, -1},
    {"karin", "blink_R", "eye", 9, -1},
    {"karin", "jitome_L", "eye", 10, -1},
    {"karin", "jitome_R", "eye", 11, -1},
    {"karin", "surprise_L", "eye", 12, -1},
    {"karin", "surprise_R", "eye", 13, -1},
    {"karin", "LowerEyelid_up_L", "eye", 14, -1},
    {"karin", "LowerEyelid_up_R", "eye", 15, -1},
    {"karin", "kuchi_A", "mouth", 16, -1},
    {"karin", "kuchi_U", "mouth", 17, -1},
    {"karin", "kuchi_smile_1_L", "mouth", 18, -1},
    {"karin", "kuchi_smile_1_R", "mouth", 19, -1},
    {"karin", "kuchi_angry_1_L", "mouth", 20, -1},
    {"karin", "kuchi_angry_1_R", "mouth", 21, -1},
    {"karin", "kuchi_wide", "mouth", 76, -1},
    {"karin", "kuchi_narrow", "mouth", 58, -1},
    {"karin", "kuchi_up", "mouth", 28, -1},
    {"karin", "kuchi_down", "mouth", 29, -1},
    {"karin", "LookUp", "gaze", 30, -1},
    {"karin", "LookDown", "gaze", 31, -1},
    {"karin", "LookLeft", "gaze", 32, -1},
    {"karin", "LookRight", "gaze", 33, -1},
    {"kipfel", "eyebrow_up_left", "brow", 0, -1},
    {"kipfel", "eyebrow_up_right", "brow", 1, -1},
    {"kipfel", "eyebrow_down_left", "brow", 2, -1},
    {"kipfel", "eyebrow_down_right", "brow", 3, -1},
    {"kipfel", "eyebrow_trouble_left", "brow", 4, -1},
    {"kipfel", "eyebrow_trouble_right", "brow", 5, -1},
    {"kipfel", "eyebrow_angry_left", "brow", 6, -1},
    {"kipfel", "eyebrow_angry_right", "brow", 7, -1},
    {"kipfel", "eye_close_left", "eye", 8, -1},
    {"kipfel", "eye_close_right", "eye", 9, -1},
    {"kipfel", "eye_jitome_left", "eye", 10, -1},
    {"kipfel", "eye_jitome_right", "eye", 11, -1},
    {"kipfel", "eye_open_left", "eye", 12, -1},
    {"kipfel", "eye_open_right", "eye", 13, -1},
    {"kipfel", "eye_under_up_left", "eye", 14, -1},
    {"kipfel", "eye_under_up_right", "eye", 15, -1},
    {"kipfel", "option_pout_left", "nose_cheek", 48, -1},
    {"kipfel", "option_pout_right", "nose_cheek", 49, -1},
    {"kipfel", "mouth_a", "mouth", 16, -1},
    {"kipfel", "mouth_u", "mouth", 17, -1},
    {"kipfel", "mouth_smile2_left", "mouth", 18, -1},
    {"kipfel", "mouth_smile2_right", "mouth", 19, -1},
    {"kipfel", "mouth_sad_left", "mouth", 20, -1},
    {"kipfel", "mouth_sad_right", "mouth", 21, -1},
    {"kipfel", "mouth_wide_left", "mouth", 22, -1},
    {"kipfel", "mouth_wide_right", "mouth", 23, -1},
    {"kipfel", "mouth_narrow_left", "mouth", 24, -1},
    {"kipfel", "mouth_narrow_right", "mouth", 25, -1},
    {"kipfel", "mouth_position_left", "mouth", 59, -1},
    {"kipfel", "mouth_position_right", "mouth", 60, -1},
    {"kipfel", "mouth_position_up", "mouth", 28, -1},
    {"kipfel", "mouth_position_down", "mouth", 29, -1},
    {"kipfel", "eye_up", "gaze", 30, -1},
    {"kipfel", "eye_down", "gaze", 31, -1},
    {"kipfel", "eye_left", "gaze", 32, -1},
    {"kipfel", "eye_right", "gaze", 33, -1},
    {"mafuyu", "eyebrow_上_L", "brow", 0, -1},
    {"mafuyu", "eyebrow_上_R", "brow", 1, -1},
    {"mafuyu", "eyebrow_下_L", "brow", 2, -1},
    {"mafuyu", "eyebrow_下_R", "brow", 3, -1},
    {"mafuyu", "eyebrow_悲しい_L", "brow", 4, -1},
    {"mafuyu", "eyebrow_悲しい_R", "brow", 5, -1},
    {"mafuyu", "eyebrow_怒り_L", "brow", 6, -1},
    {"mafuyu", "eyebrow_怒り_R", "brow", 7, -1},
    {"mafuyu", "eye_ウインク2_L", "eye", 8, -1},
    {"mafuyu", "eye_ウインク2_R", "eye", 9, -1},
    {"mafuyu", "eye_ジト目_L", "eye", 10, -1},
    {"mafuyu", "eye_ジト目_R", "eye", 11, -1},
    {"mafuyu", "eye_驚く_L", "eye", 12, -1},
    {"mafuyu", "eye_驚く_R", "eye", 13, -1},
    {"mafuyu", "eye_下まぶた_上げ_L", "eye", 14, -1},
    {"mafuyu", "eye_下まぶた_上げ_R", "eye", 15, -1},
    {"mafuyu", "extra_ほっぺぷくー_L", "nose_cheek", 48, -1},
    {"mafuyu", "extra_ほっぺぷくー_R", "nose_cheek", 49, -1},
    {"mafuyu", "mouth_あ", "mouth", 16, -1},
    {"mafuyu", "mouth_う", "mouth", 17, -1},
    {"mafuyu", "口角上げ", "mouth", 77, -1},
    {"mafuyu", "口角下げ", "mouth", 69, -1},
    {"mafuyu", "mouth_口横のばし_L", "mouth", 22, -1},
    {"mafuyu", "mouth_口横のばし_R", "mouth", 23, -1},
    {"mafuyu", "mouth_口横ちぢめ_L", "mouth", 24, -1},
    {"mafuyu", "mouth_口横ちぢめ_R", "mouth", 25, -1},
    {"mafuyu", "mouth_口移動↑", "mouth", 28, -1},
    {"mafuyu", "mouth_口移動↓", "mouth", 29, -1},
    {"mafuyu", "eye_瞳移動_上_L", "gaze", 37, -1},
    {"mafuyu", "eye_瞳移動_上_R", "gaze", 41, -1},
    {"mafuyu", "eye_瞳移動_下_L", "gaze", 38, -1},
    {"mafuyu", "eye_瞳移動_下_R", "gaze", 42, -1},
    {"mafuyu", "eye_左を見る", "gaze", 32, -1},
    {"mafuyu", "eye_右を見る", "gaze", 33, -1},
    {"manuka", "brow_tail_up_L", "brow", 0, -1},
    {"manuka", "brow_tail_up_R", "brow", 1, -1},
    {"manuka", "brow_down_L", "brow", 2, -1},
    {"manuka", "brow_down_R", "brow", 3, -1},
    {"manuka", "brow_head_up_L", "brow", 4, -1},
    {"manuka", "brow_head_up_R", "brow", 5, -1},
    {"manuka", "brow_anger_L", "brow", 6, -1},
    {"manuka", "brow_anger_R", "brow", 7, -1},
    {"manuka", "eye_close_L", "eye", 8, -1},
    {"manuka", "eye_close_R", "eye", 9, -1},
    {"manuka", "eye_jito_L", "eye", 10, -1},
    {"manuka", "eye_jito_R", "eye", 11, -1},
    {"manuka", "eye_open_L", "eye", 12, -1},
    {"manuka", "eye_open_R", "eye", 13, -1},
    {"manuka", "eye_under_up_L", "eye", 14, -1},
    {"manuka", "eye_under_up_R", "eye", 15, -1},
    {"manuka", "mouth_a", "mouth", 16, -1},
    {"manuka", "mouth_u", "mouth", 17, -1},
    {"manuka", "mouth_smile_L", "mouth", 18, -1},
    {"manuka", "mouth_smile_R", "mouth", 19, -1},
    {"manuka", "mouth_sad_L", "mouth", 20, -1},
    {"manuka", "mouth_sad_R", "mouth", 21, -1},
    {"manuka", "mouth_wide_L", "mouth", 22, -1},
    {"manuka", "mouth_wide_R", "mouth", 23, -1},
    {"manuka", "mouth_narrow_L", "mouth", 24, -1},
    {"manuka", "mouth_narrow_R", "mouth", 25, -1},
    {"manuka", "mouth_H_L", "mouth", 26, -1},
    {"manuka", "mouth_H_R", "mouth", 27, -1},
    {"manuka", "mouth_crooked_L", "mouth", 59, -1},
    {"manuka", "mouth_crooked_R", "mouth", 60, -1},
    {"manuka", "eye_up", "gaze", 30, -1},
    {"manuka", "eye_down", "gaze", 31, -1},
    {"manuka", "eye_left", "gaze", 32, -1},
    {"manuka", "eye_right", "gaze", 33, -1},
    {"maya", "眉_上", "brow", 78, -1},
    {"maya", "眉_下", "brow", 79, -1},
    {"maya", "眉_斜め1", "brow", 36, -1},
    {"maya", "怒り", "brow", 80, -1},
    {"maya", "ウィンク２", "eye", 81, -1},
    {"maya", "ｳｨﾝｸ２右", "eye", 82, -1},
    {"maya", "おっとり_L", "eye", 10, -1},
    {"maya", "おっとり_R", "eye", 11, -1},
    {"maya", "びっくり_L", "eye", 83, -1},
    {"maya", "びっくり_R", "eye", 84, -1},
    {"maya", "下まつ毛_上_L", "eye", 85, -1},
    {"maya", "下まつ毛_上_R", "eye", 86, -1},
    {"maya", "ぷくー", "nose_cheek", 47, -1},
    {"maya", "あ", "mouth", 87, -1},
    {"maya", "う", "mouth", 17, -1},
    {"maya", "口角上げL", "mouth", 88, -1},
    {"maya", "口角上げR", "mouth", 89, -1},
    {"maya", "口角下げ", "mouth", 90, -1},
    {"maya", "口_横幅1", "mouth", 91, -1},
    {"maya", "口_横幅2", "mouth", 58, -1},
    {"maya", "口_上", "mouth", 28, -1},
    {"maya", "口_下", "mouth", 29, -1},
    {"maya", "瞳上", "gaze", 30, -1},
    {"maya", "瞳下", "gaze", 31, -1},
    {"maya", "瞳左", "gaze", 32, -1},
    {"maya", "瞳右", "gaze", 33, -1},
    {"maya", "ウィンク", "eye", 92, -1},
    {"maya", "ウィンク右", "eye", 93, -1},
    {"maya", "え", "mouth", 94, -1},
    {"milltina", "brow_up_L", "brow", 0, -1},
    {"milltina", "brow_up_R", "brow", 1, -1},
    {"milltina", "brow_down_L", "brow", 2, -1},
    {"milltina", "brow_down_R", "brow", 3, -1},
    {"milltina", "brow_sad_1_L", "brow", 4, -1},
    {"milltina", "brow_sad_1_R", "brow", 5, -1},
    {"milltina", "brow_anger_3_L", "brow", 6, -1},
    {"milltina", "brow_anger_3_R", "brow", 7, -1},
    {"milltina", "eye_close_L", "eye", 8, -1},
    {"milltina", "eye_close_R", "eye", 9, -1},
    {"milltina", "eye_zitome_1_L", "eye", 10, -1},
    {"milltina", "eye_zitome_1_R", "eye", 11, -1},
    {"milltina", "eye_bikkuri_L", "eye", 12, -1},
    {"milltina", "eye_bikkuri_R", "eye", 13, -1},
    {"milltina", "eye_under_up_L", "eye", 14, -1},
    {"milltina", "eye_under_up_R", "eye", 15, -1},
    {"milltina", "eye_look_up", "gaze", 30, -1},
    {"milltina", "eye_look_down", "gaze", 31, -1},
    {"milltina", "eye_look_left", "gaze", 32, -1},
    {"milltina", "eye_look_right", "gaze", 33, -1},
    {"milltina", "option_cheek_pout_L", "nose_cheek", 48, -1},
    {"milltina", "option_cheek_pout_R", "nose_cheek", 49, -1},
    {"milltina", "vrc.v_e", "mouth", 16, -1},
    {"milltina", "mouth_u_1", "mouth", 17, -1},
    {"milltina", "mouth_happy_1_L", "mouth", 18, -1},
    {"milltina", "mouth_happy_1_R", "mouth", 19, -1},
    {"milltina", "mouth_sad_1_L", "mouth", 20, -1},
    {"milltina", "mouth_sad_1_R", "mouth", 21, -1},
    {"milltina", "mouth_wide_L", "mouth", 22, -1},
    {"milltina", "mouth_wide_R", "mouth", 23, -1},
    {"milltina", "mouth_narrow_L", "mouth", 24, -1},
    {"milltina", "mouth_narrow_R", "mouth", 25, -1},
    {"milltina", "option_nose_up", "nose_cheek", 70, -1},
    {"milltina", "vrc.v_ch", "mouth", 71, -1},
    {"milltina", "mouth_H_2_L", "mouth", 52, -1},
    {"milltina", "mouth_H_2_R", "mouth", 53, -1},
    {"milltina", "vrc.v_rr", "mouth", 72, -1},
    {"milltina", "mouth_H_1_L", "mouth", 26, -1},
    {"milltina", "mouth_H_1_R", "mouth", 27, -1},
    {"milltina", "mouth_crooked_1_L", "mouth", 59, -1},
    {"milltina", "mouth_crooked_1_R", "mouth", 60, -1},
    {"milltina", "mouth_position_up", "mouth", 28, -1},
    {"milltina", "mouth_position_down", "mouth", 29, -1},
    {"milltina", "option_jaw_short", "mouth", 61, -1},
    {"milltina", "option_morph_narrow", "nose_cheek", 73, -1},
    {"milltina", "mouth_position_back", "mouth", 74, -1},
    {"milltina", "mouth_calm_2", "mouth", 64, -1},
    {"mmd", "ウィンク２", "eye", 8, -1},
    {"mmd", "ｳｨﾝｸ２右", "eye", 9, -1},
    {"mmd", "まばたき", "eye", 95, -1},
    {"mmd", "びっくり", "eye", 96, -1},
    {"mmd", "じと目", "eye", 97, -1},
    {"mmd", "下瞼上げ", "eye", 98, -1},
    {"mmd", "あ", "mouth", 16, -1},
    {"mmd", "う", "mouth", 17, -1},
    {"mmd", "口角上げ", "mouth", 99, -1},
    {"mmd", "口角上げ左", "mouth", 100, -1},
    {"mmd", "口角上げ右", "mouth", 101, -1},
    {"mmd", "口角下げ", "mouth", 102, -1},
    {"mmd", "口角下げ左", "mouth", 20, -1},
    {"mmd", "口角下げ右", "mouth", 21, -1},
    {"mmd", "口横広げ", "mouth", 76, -1},
    {"mmd", "口横狭く", "mouth", 58, -1},
    {"mmd", "口上", "mouth", 103, -1},
    {"mmd", "口下", "mouth", 104, -1},
    {"mmd", "上", "brow", 105, -1},
    {"mmd", "下", "brow", 106, -1},
    {"mmd", "困る", "brow", 36, -1},
    {"mmd", "怒り", "brow", 65, -1},
    {"moko", "eyebrow_up_L", "brow", 0, -1},
    {"moko", "eyebrow_up_R", "brow", 1, -1},
    {"moko", "eyebrow_down_L", "brow", 2, -1},
    {"moko", "eyebrow_down_R", "brow", 3, -1},
    {"moko", "eyebrow_lower_L", "brow", 4, -1},
    {"moko", "eyebrow_lower_R", "brow", 5, -1},
    {"moko", "eyebrow_negative_L", "brow", 6, -1},
    {"moko", "eyebrow_negative_R", "brow", 7, -1},
    {"moko", "eye_wink2_L", "eye", 8, -1},
    {"moko", "eye_wink2_R", "eye", 9, -1},
    {"moko", "eye_scornful_L", "eye", 10, -1},
    {"moko", "eye_scornful_R", "eye", 11, -1},
    {"moko", "eye_surprized_L", "eye", 12, -1},
    {"moko", "eye_surprized_R", "eye", 13, -1},
    {"moko", "eye_lowereyelid_raise_L", "eye", 14, -1},
    {"moko", "eye_lowereyelid_raise_R", "eye", 15, -1},
    {"moko", "cheek_plump_L", "nose_cheek", 48, -1},
    {"moko", "cheek_plump_R", "nose_cheek", 49, -1},
    {"moko", "mouth_aa", "mouth", 16, -1},
    {"moko", "mouth_ou", "mouth", 17, -1},
    {"moko", "mouth_raise_L", "mouth", 18, -1},
    {"moko", "mouth_raise_R", "mouth", 19, -1},
    {"moko", "mouth_lower_L", "mouth", 20, -1},
    {"moko", "mouth_lower_R", "mouth", 21, -1},
    {"moko", "mouth_widen", "mouth", 76, -1},
    {"moko", "pupil_up", "gaze", 30, -1},
    {"moko", "pupil_down", "gaze", 31, -1},
    {"moko", "pupil_left", "gaze", 32, -1},
    {"moko", "pupil_right", "gaze", 33, -1},
    {"nitco", "eyebrows_up", "brow", 105, -1},
    {"nitco", "eyebrows_down", "brow", 106, -1},
    {"nitco", "eyebrows_sad", "brow", 36, -1},
    {"nitco", "eyebrows_angry", "brow", 65, -1},
    {"nitco", "eye_blink_left", "eye", 8, -1},
    {"nitco", "eye_blink_right", "eye", 9, -1},
    {"nitco", "eye_zitome", "eye", 107, -1},
    {"nitco", "eye_open", "eye", 96, -1},
    {"nitco", "mouth_a", "mouth", 16, -1},
    {"nitco", "mouth_u", "mouth", 17, -1},
    {"nitco", "mouth_fun", "mouth", 77, -1},
    {"nitco", "mouth_frown", "mouth", 69, -1},
    {"nitco", "mouth_stretch", "mouth", 76, -1},
    {"nitco", "mouth_shrink", "mouth", 58, -1},
    {"nitco", "VRM_lookup", "gaze", 30, -1},
    {"nitco", "VRM_lookdown", "gaze", 31, -1},
    {"nitco", "VRM_lookleft", "gaze", 32, -1},
    {"nitco", "VRM_lookright", "gaze", 33, -1},
    {"repi", "eyebrow_tail_UP.L", "brow", 0, -1},
    {"repi", "eyebrow_tail_UP.R", "brow", 1, -1},
    {"repi", "eyebrow_position_DOWN.L", "brow", 2, -1},
    {"repi", "eyebrow_position_DOWN.R", "brow", 3, -1},
    {"repi", "eyebrow_inner_UP.L", "brow", 4, -1},
    {"repi", "eyebrow_inner_UP.R", "brow", 5, -1},
    {"repi", "eyebrow_angry1.L", "brow", 6, -1},
    {"repi", "eyebrow_angry1.R", "brow", 7, -1},
    {"repi", "eye_close.L", "eye", 8, -1},
    {"repi", "eye_close.R", "eye", 9, -1},
    {"repi", "eye_zito2.L", "eye", 10, -1},
    {"repi", "eye_zito2.R", "eye", 11, -1},
    {"repi", "eyelid_upper_UP1.L", "eye", 12, -1},
    {"repi", "eyelid_upper_UP1.R", "eye", 13, -1},
    {"repi", "eyelid_lower_UP.L", "eye", 14, -1},
    {"repi", "eyelid_lower_UP.R", "eye", 15, -1},
    {"repi", "cheek_puff.L", "nose_cheek", 48, -1},
    {"repi", "cheek_puff.R", "nose_cheek", 49, -1},
    {"repi", "mouth_a1", "mouth", 16, -1},
    {"repi", "mouth_u2", "mouth", 17, -1},
    {"repi", "mouth_joy.L", "mouth", 18, -1},
    {"repi", "mouth_joy.R", "mouth", 19, -1},
    {"repi", "mouth_sad.L", "mouth", 20, -1},
    {"repi", "mouth_sad.R", "mouth", 21, -1},
    {"repi", "mouth_wide", "mouth", 76, -1},
    {"repi", "mouth_narrow", "mouth", 58, -1},
    {"repi", "mouth_H.L", "mouth", 26, -1},
    {"repi", "mouth_H.R", "mouth", 27, -1},
    {"repi", "mouth_position_L", "mouth", 59, -1},
    {"repi", "mouth_position_R", "mouth", 60, -1},
    {"repi", "mouth_position_UP", "mouth", 28, -1},
    {"repi", "mouth_position_DOWN", "mouth", 29, -1},
    {"repi", "eye_look_UP", "gaze", 30, -1},
    {"repi", "eye_look_DOWN", "gaze", 31, -1},
    {"repi", "eye_look_L", "gaze", 32, -1},
    {"repi", "eye_look_R", "gaze", 33, -1},
    {"sairou", "上", "brow", 105, -1},
    {"sairou", "まゆ下左", "brow", 2, -1},
    {"sairou", "まゆ下右", "brow", 3, -1},
    {"sairou", "困りまゆ左", "brow", 4, -1},
    {"sairou", "困りまゆ右", "brow", 5, -1},
    {"sairou", "怒まゆ左", "brow", 6, -1},
    {"sairou", "怒まゆ右", "brow", 7, -1},
    {"sairou", "ウィンク２", "eye", 8, -1},
    {"sairou", "ウィンク２右", "eye", 9, -1},
    {"sairou", "ジト目", "eye", 107, -1},
    {"sairou", "まぶた上げ左", "eye", 12, -1},
    {"sairou", "まぶた上げ右", "eye", 13, -1},
    {"sairou", "ほほ上げ", "eye", 75, -1},
    {"sairou", "あ", "mouth", 16, -1},
    {"sairou", "う", "mouth", 17, -1},
    {"sairou", "口角上げ", "mouth", 77, -1},
    {"sairou", "口角下げ", "mouth", 69, -1},
    {"sairou", "口横広げ", "mouth", 76, -1},
    {"sairou", "すぼめ", "mouth", 58, -1},
    {"sairou", "口上", "mouth", 28, -1},
    {"sairou", "口下", "mouth", 29, -1},
    {"sairou", "視線上", "gaze", 30, -1},
    {"sairou", "視線下", "gaze", 31, -1},
    {"sairou", "視線左", "gaze", 32, -1},
    {"sairou", "視線右", "gaze", 33, -1},
    {"mizuki", "up_____上__L", "brow", -1, LiftL, L"左抬眉"},
    {"mizuki", "up_____上__R", "brow", -1, LiftR, L"右抬眉"},
    {"mizuki", "down_____下__L", "brow", mizukiDownL, -1, L"左压眉"},
    {"mizuki", "down_____下__R", "brow", mizukiDownR, -1, L"右压眉"},
    {"mizuki", "Sad_____悲__L", "brow", -1, InnerUpL, L"左委屈眉"},
    {"mizuki", "Sad_____悲__R", "brow", -1, InnerUpR, L"右委屈眉"},
    {"mizuki", "Anger_____怒__L", "brow", -1, BringL, L"左皱眉", true},
    {"mizuki", "Anger_____怒__R", "brow", -1, BringR, L"右皱眉", true},
    {"mizuki", "surprised_____驚き__L", "brow", -1, BrowSurpL, L"左惊讶眉"},
    {"mizuki", "surprised_____驚き__R", "brow", -1, BrowSurpR, L"右惊讶眉"},
    {"mizuki", "close_____まばたき__L", "eye", mizukiCloseL, -1, L"左闭眼"},
    {"mizuki", "close_____まばたき__R", "eye", mizukiCloseR, -1, L"右闭眼"},
    {"mizuki", "joy_____笑い__L", "eye", mizukiJoyL, -1, L"左笑眼"},
    {"mizuki", "joy_____笑い__R", "eye", mizukiJoyR, -1, L"右笑眼"},
    {"mizuki", "narrow_____薄目__L", "eye", -1, HalfL, L"左半闭眼"},
    {"mizuki", "narrow_____薄目__R", "eye", -1, HalfR, L"右半闭眼"},
    {"mizuki", "eyelid_lower_up_____下瞼_上__L", "eye", -1, SquintL, L"左下眼睑上提"},
    {"mizuki", "eyelid_lower_up_____下瞼_上__R", "eye", -1, SquintR, L"右下眼睑上提"},
    {"mizuki", "open_____驚き__L", "eye", -1, EyeWideL, L"左睁大眼睛"},
    {"mizuki", "open_____驚き__R", "eye", -1, EyeWideR, L"右睁大眼睛"},
    {"mizuki", "up_____瞳_上", "gaze", -1, GazeUp, L"向上看"},
    {"mizuki", "down_____瞳_下", "gaze", -1, GazeDown, L"向下看"},
    {"mizuki", "Left_____瞳_左", "gaze", -1, GazeLeft, L"向角色左侧看"},
    {"mizuki", "right_____瞳_右", "gaze", -1, GazeRight, L"向角色右侧看"},
    {"mizuki", "cheek_puku_____ぷく", "nose_cheek", 47, -1, L"鼓腮"},
    {"mizuki", "頬あげ", "nose_cheek", 75, -1, L"脸颊上提"},
    {"mizuki", "mouth_a_____あ", "mouth", -1, A, L"张口 A"},
    {"mizuki", "mouth_i_____い", "mouth", -1, IShape, L"横展小开口 I"},
    {"mizuki", "mouth_u_____う", "mouth", -1, U, L"撮唇 U"},
    {"mizuki", "mouth_e_____え", "mouth", -1, E, L"横展开口 E"},
    {"mizuki", "mouth_o_____お", "mouth", -1, O, L"圆口 O"},
    {"mizuki", "mouth_smile_____笑顔__L", "mouth", -1, SmileL, L"左嘴角上扬"},
    {"mizuki", "mouth_smile_____笑顔__R", "mouth", -1, SmileR, L"右嘴角上扬"},
    {"mizuki", "mouth_sad_____悲__L", "mouth", -1, FrownL, L"左嘴角下压"},
    {"mizuki", "mouth_sad_____悲__R", "mouth", -1, FrownR, L"右嘴角下压"},
    {"mizuki", "mouth_wide_____伸ばす__L", "mouth", -1, StretchL, L"左嘴角外拉"},
    {"mizuki", "mouth_wide_____伸ばす__R", "mouth", -1, StretchR, L"右嘴角外拉"},
    {"mizuki", "mouth_narrow_____縮める__L", "mouth", -1, PurseL, L"左嘴角内收"},
    {"mizuki", "mouth_narrow_____縮める__R", "mouth", -1, PurseR, L"右嘴角内收"},
    {"mizuki", "mouth_straight_____まっすぐ", "mouth", 64, -1, L"抿唇"},
    {"mizuki", "tang_1_____舌", "tongue", -1, TongueCue, L"伸舌"},
    {"endfield", "browDownLeft", "brow", 34, -1},
    {"endfield", "browDownRight", "brow", 35, -1},
    {"endfield", "browInnerUp", "brow", 36, -1},
    {"endfield", "BrowInnerUpLeft", "brow", 4, -1},
    {"endfield", "BrowInnerUpRight", "brow", 5, -1},
    {"endfield", "browOuterUpLeft", "brow", 0, -1},
    {"endfield", "browOuterUpRight", "brow", 1, -1},
    {"endfield", "eyeBlinkLeft", "eye", 8, -1},
    {"endfield", "eyeBlinkRight", "eye", 9, -1},
    {"endfield", "eyeWideLeft", "eye", efWideL, -1},
    {"endfield", "eyeWideRight", "eye", efWideR, -1},
    {"endfield", "eyeSquintLeft", "eye", efSquintL, -1},
    {"endfield", "eyeSquintRight", "eye", efSquintR, -1},
    {"endfield", "eyeLookUpLeft", "gaze", 37, -1},
    {"endfield", "eyeLookDownLeft", "gaze", 38, -1},
    {"endfield", "eyeLookInLeft", "gaze", 39, -1},
    {"endfield", "eyeLookOutLeft", "gaze", 40, -1},
    {"endfield", "eyeLookUpRight", "gaze", 41, -1},
    {"endfield", "eyeLookDownRight", "gaze", 42, -1},
    {"endfield", "eyeLookInRight", "gaze", 43, -1},
    {"endfield", "eyeLookOutRight", "gaze", 44, -1},
    {"endfield", "LookUpLeft", "gaze", 37, -1},
    {"endfield", "LookDownLeft", "gaze", 38, -1},
    {"endfield", "LookInLeft", "gaze", 39, -1},
    {"endfield", "LookOutLeft", "gaze", 40, -1},
    {"endfield", "LookUpRight", "gaze", 41, -1},
    {"endfield", "LookDownRight", "gaze", 42, -1},
    {"endfield", "LookInRight", "gaze", 43, -1},
    {"endfield", "LookOutRight", "gaze", 44, -1},
    {"endfield", "noseSneerLeft", "nose_cheek", efSneerL, -1},
    {"endfield", "noseSneerRight", "nose_cheek", efSneerR, -1},
    {"endfield", "cheekSquintLeft", "nose_cheek", efCheekL, -1},
    {"endfield", "cheekSquintRight", "nose_cheek", efCheekR, -1},
    {"endfield", "cheekPuff", "nose_cheek", efPuff, -1},
    {"endfield", "CheekPuffLeft", "nose_cheek", efPuffL, -1},
    {"endfield", "CheekPuffRight", "nose_cheek", efPuffR, -1},
    {"endfield", "mouthSmileLeft", "mouth", efSmileL, -1},
    {"endfield", "mouthSmileRight", "mouth", efSmileR, -1},
    {"endfield", "mouthFrownLeft", "mouth", efFrownL, -1},
    {"endfield", "mouthFrownRight", "mouth", efFrownR, -1},
    {"endfield", "jawOpen", "jaw", efA, -1},
    {"endfield", "ef_E", "mouth", efE, -1, L"终末地口型 E"},
    {"endfield", "ef_I", "mouth", efI, -1, L"终末地口型 I"},
    {"endfield", "ef_U", "mouth", efU, -1, L"终末地口型 U"},
};
inline constexpr Template templates[]={
    {"shinano", "Shinano（信浓）", 0, 42},
    {"airi", "Airi（愛莉）", 42, 34},
    {"arkit", "ARKit 52", 76, 64},
    {"chocolat", "Chocolat / Plum / Lime", 140, 36},
    {"eku", "EKU", 176, 45},
    {"kaguya", "Kaguya（かぐや）", 221, 36},
    {"karin", "Karin（カリン）", 257, 30},
    {"kipfel", "Kipfel", 287, 36},
    {"mafuyu", "Mafuyu（真冬）", 323, 34},
    {"manuka", "Manuka / Kumaly / Rindo / Selestia", 357, 34},
    {"maya", "Maya（舞夜）", 391, 29},
    {"milltina", "Milltina", 420, 47},
    {"mmd", "MMD", 467, 22},
    {"moko", "Moko", 489, 29},
    {"nitco", "nitco（ニトコ）", 518, 18},
    {"repi", "Repi（レピ）", 536, 36},
    {"sairou", "sairou（犀楼）", 572, 25},
    {"mizuki", "Mizuki（瑞希）", 597, 41},
    {"endfield", "Endfield（终末地）", 638, 44, 2, 3},
};
inline constexpr Alternative alternatives[]={
    {83, "EyeClosedLeft", 0},
    {84, "EyeClosedRight", 0},
    {76, "BrowLowererLeft", 0},
    {77, "BrowLowererRight", 0},
    {76, "BrowPinchLeft", 0},
    {77, "BrowPinchRight", 0},
    {134, "MouthClosed", 0},
    {126, "LipFunnel", 0},
    {127, "LipPucker", 0},
    {132, "LipSuckUpper", 0},
    {133, "LipSuckLower", 0},
    {112, "MouthCornerPullLeft", 0},
    {113, "MouthCornerPullRight", 0},
    {130, "MouthRaiserUpper", 0},
    {131, "MouthRaiserLower", 0},
    {128, "MouthUpperLeft", 0},
    {129, "MouthUpperRight", 0},
    {114, "MouthSadLeft", 0},
    {115, "MouthSadRight", 0},
    {83, "Eye_Left_Blink", 0},
    {84, "Eye_Right_Blink", 0},
    {85, "Eye_Left_Wide", 0},
    {86, "Eye_Right_Wide", 0},
    {87, "Eye_Left_Squeeze", 0},
    {88, "Eye_Right_Squeeze", 0},
    {89, "Eye_Left_Up", 0},
    {93, "Eye_Right_Up", 0},
    {90, "Eye_Left_Down", 0},
    {94, "Eye_Right_Down", 0},
    {135, "Jaw_Open", 0},
    {136, "Jaw_Forward", 0},
    {137, "Jaw_Left", 0},
    {138, "Jaw_Right", 0},
    {134, "Mouth_Ape_Shape", 0},
    {127, "Mouth_Pout", 0},
    {112, "Mouth_Smile_Left", 0},
    {113, "Mouth_Smile_Right", 0},
    {114, "Mouth_Sad_Left", 0},
    {115, "Mouth_Sad_Right", 0},
    {122, "Mouth_Upper_UpLeft", 0},
    {123, "Mouth_Upper_UpRight", 0},
    {124, "Mouth_Lower_DownLeft", 0},
    {125, "Mouth_Lower_DownRight", 0},
    {132, "Mouth_Upper_Inside", 0},
    {133, "Mouth_Lower_Inside", 0},
    {128, "Mouth_Upper_Left", 0},
    {129, "Mouth_Upper_Right", 0},
    {110, "Cheek_Puff_Left", 0},
    {111, "Cheek_Puff_Right", 0},
    {139, "Tongue_LongStep1", 0},
    {140, "eyebrow_up_L", 1},
    {141, "eyebrow_up_R", 1},
    {148, "eye_brink_1_L", 1},
    {149, "eye_brink_1_R", 1},
    {150, "eye_jito_1_L", 1},
    {151, "eye_jito_1_R", 1},
    {156, "cheek_puku-_L", 1},
    {157, "cheek_puku-_R", 1},
    {158, "A", 1},
    {159, "U", 1},
    {160, "mouth_smile_L", 1},
    {161, "mouth_smile_R", 1},
    {162, "mouth_angry_L", 1},
    {163, "mouth_angry_R", 1},
    {172, "eye_look_up", 1},
    {174, "eye_look_left", 1},
    {175, "eye_look_right", 1},
    {357, "brow_up_L", 1},
    {358, "brow_up_R", 1},
    {361, "brow_tare_L", 1},
    {362, "brow_tare_R", 1},
    {467, "ウインク２", 1},
    {467, "ウィンク２左", 2},
    {467, "ウィンク左２", 3},
    {467, "ウィンク", 4},
    {467, "ウインク", 5},
    {467, "ウィンク左", 6},
    {467, "wink2", 7},
    {467, "wink", 8},
    {468, "ウインク２右", 1},
    {468, "ウィンク右２", 2},
    {468, "ウインク右２", 3},
    {468, "ウィンク２R", 4},
    {468, "ウィンク右", 5},
    {468, "ウインク右", 6},
    {468, "wink2_r", 7},
    {468, "wink_r", 8},
    {469, "瞬き", 1},
    {469, "blink", 2},
    {469, "眨眼", 3},
    {469, "闭眼", 4},
    {469, "目閉じ", 5},
    {470, "見開き", 1},
    {470, "驚き", 2},
    {470, "surprised", 3},
    {471, "ジト目", 1},
    {471, "半目", 2},
    {472, "下眼上", 1},
    {472, "下まつ毛上げ", 2},
    {472, "下まぶた上げ", 3},
    {472, "下眼睑上", 4},
    {472, "眼睑上", 5},
    {472, "眼睑上1", 6},
    {473, "ア", 1},
    {473, "あ２", 2},
    {473, "あ2", 3},
    {473, "あ3", 4},
    {473, "あ4", 5},
    {473, "あ5", 6},
    {473, "あ6", 7},
    {473, "あ7", 8},
    {473, "あ8", 9},
    {473, "あ9", 10},
    {473, "あ10", 11},
    {473, "あ1", 12},
    {474, "ウ", 1},
    {474, "う1", 2},
    {474, "う2", 3},
    {475, "口角上", 1},
    {475, "にこり口", 2},
    {475, "微笑", 3},
    {475, "にやり", 4},
    {475, "にやり２2", 5},
    {475, "にやり２3", 6},
    {476, "口角上左", 1},
    {476, "左口角上げ", 2},
    {476, "にこり左", 3},
    {476, "にこり1左", 4},
    {476, "にこり2左", 5},
    {477, "口角上右", 1},
    {477, "右口角上げ", 2},
    {477, "にこり右", 3},
    {477, "にこり1右", 4},
    {477, "にこり2右", 5},
    {478, "口角下", 1},
    {478, "への字", 2},
    {478, "∧", 3},
    {478, "口角下げ1", 4},
    {478, "口角下げ2", 5},
    {479, "口角下左", 1},
    {479, "左口角下げ", 2},
    {479, "口角下げ1左", 3},
    {480, "口角下右", 1},
    {480, "右口角下げ", 2},
    {480, "口角下げ1右", 3},
    {481, "口横広げる", 1},
    {481, "口横伸ばし", 2},
    {481, "口横広", 3},
    {482, "口横狭め", 1},
    {482, "口横缩げ", 2},
    {482, "口横縮め", 3},
    {482, "口すぼめ", 4},
    {482, "口横狭", 5},
    {483, "上唇上げ", 1},
    {484, "下唇下げ", 1},
    {485, "眉上", 1},
    {485, "眉上げ", 2},
    {486, "眉下", 1},
    {486, "眉下げ", 2},
    {486, "真面目", 3},
    {487, "困り", 1},
    {487, "眉困り", 2},
    {488, "眉怒り", 1},
    {617, "瞳_上", 1},
    {645, "EyeClosedLeft", 0},
    {646, "EyeClosedRight", 0},
    {638, "BrowLowererLeft", 0},
    {639, "BrowLowererRight", 0},
    {638, "BrowPinchLeft", 0},
    {639, "BrowPinchRight", 0},
    {674, "MouthCornerPullLeft", 0},
    {675, "MouthCornerPullRight", 0},
    {676, "MouthSadLeft", 0},
    {677, "MouthSadRight", 0},
    {645, "Eye_Left_Blink", 0},
    {646, "Eye_Right_Blink", 0},
    {647, "Eye_Left_Wide", 0},
    {648, "Eye_Right_Wide", 0},
    {649, "Eye_Left_Squeeze", 0},
    {650, "Eye_Right_Squeeze", 0},
    {651, "Eye_Left_Up", 0},
    {655, "Eye_Right_Up", 0},
    {652, "Eye_Left_Down", 0},
    {656, "Eye_Right_Down", 0},
    {678, "Jaw_Open", 0},
    {674, "Mouth_Smile_Left", 0},
    {675, "Mouth_Smile_Right", 0},
    {676, "Mouth_Sad_Left", 0},
    {677, "Mouth_Sad_Right", 0},
    {672, "Cheek_Puff_Left", 0},
    {673, "Cheek_Puff_Right", 0},
};
inline constexpr Blocker blockers[]={
    {469, 467},
    {469, 468},
    {475, 476},
    {475, 477},
    {478, 479},
    {478, 480},
};
