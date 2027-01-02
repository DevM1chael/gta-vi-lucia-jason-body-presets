// LuciaFit 01. Bind-time only. Positive values are shares of the game's
// garment deformation, not centimetres or measured collision distances.
struct ClothPlan {
    bool enabled = false;
    float bust[LAYERS]{}, seat[LAYERS]{}, waist[LAYERS]{}, sleeve[LAYERS]{};
    int matched = 0;
};
ClothPlan luciaPlan(int who, int stage, Dressed& d, const Vals& v) {
    ClothPlan p;
    if (who != LUCIA || stage != kStages - 1) return p;
    p.enabled = true;
    for (float& x : d.in) x = 0;
    d.love = 0;
    auto ratio = [&](const char* key, float reference) {
        const float f = valOf(v, key) / reference;
        return std::isfinite(f) ? std::clamp(f, 0.f, 1.3f) : 0.f;
    };
    const float chest = .65f*ratio("body.breast_size",32) + .35f*ratio("body.chest_fat",27);
    const float hips = .5f*ratio("body.butt_size",28) + .35f*ratio("body.butt_fat",42) + .15f*ratio("body.thigh_fat",13);
    for (int l=0; l<LAYERS; ++l) {
        if (!d.has[l] || d.owner[l].empty()) continue;
        Fit& f = d.fit[l];
        const auto name = kindOf(d.owner[l]);
        const bool dress = starts(name,"dress") || starts(name,"shirtdress");
        const bool outer = l==TOP && isJacket(d.owner[l]);
        const bool close = l==BRA || starts(name,"swimsuit") || starts(name,"bra") || starts(name,"undies");
        // Keep the explicit garment-only hem correction. Ease it a little
        // where a dress previously depended on compressing the body.
        auto ease = [](float requested, float cap) {return std::clamp(requested*.4f,0.f,cap);};
        p.bust[l] = chest * std::max(ease(f.chest,close?4.f:6.f),close?0.f:outer?3.f:dress?3.5f:l==TOP?1.5f:0.f);
        p.seat[l] = hips * std::max(ease(f.butt,5.f),dress?3.f:(!close && l==BOTTOM)?1.f:0.f);
        p.waist[l] = std::max(ease(f.under,4.f),ease(f.love,3.f));
        p.sleeve[l] = ease(f.arms,3.f);
        f.under=f.chest=f.butt=f.love=f.arms=0;
    }
    return p;
}
float clothEase(const ClothPlan& p, const char* bone, int l) {
    if (!p.enabled || !garmentName(bone) || l<0 || l>=LAYERS) return 0;
    std::string b(bone);
    for (char& c:b) if(c>='A' && c<='Z') c += 'a'-'A';
    auto has=[&](const char* str){return b.find(str)!=std::string::npos;};
    const bool front=has("_cf") || has("_lf") || has("_rf");
    if (has("_breast")) return p.bust[l];
    if (front && (has("_spine3_") || has("_spine4_"))) return p.bust[l]*(has("_spine4_")?.6f:1.f);
    if (has("_delt_") || has("_armpit")) return p.sleeve[l];
    if (has("_spine0_") || has("_spine1_")) return p.waist[l]*(front?1.f:.5f);
    if (has("_pelvis_") && !front) return p.seat[l]*(has("_lb")||has("_rb")||has("_cb")?1.f:.6f);
    if (has("_thighbutt_") || has("_thigh01_cb") || has("_thigh01_o")) return p.seat[l]*.6f;
    return 0;
}
