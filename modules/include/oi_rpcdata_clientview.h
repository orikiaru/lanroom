#pragma once
#include "oi_rpc.h"
#include "oi_json.h"
#include <memory>
#include <string>

namespace OI { namespace RpcData {
class ClientView : public ::OI::Rpc::RpcData
{
public:
    std::string sState{};
    std::string sVirt{};
    std::string sPeer{};
    std::string sMembers{};
    std::string sLocal{};
    std::string sTcp{};
    std::string sNic{};
    std::string sMode{};
    std::string sResult{};
    int32_t iEstablished{};
    int32_t iFinWait{};
    int32_t iTimeWait{};
    int32_t iSocketTotal{};
    int32_t iSocketChecked{};
    std::string sSocketResult{};
    
    explicit ClientView (){}
    ClientView ( const std::string & l_sState, const std::string & l_sVirt, const std::string & l_sPeer, const std::string & l_sMembers, const std::string & l_sLocal, const std::string & l_sTcp, const std::string & l_sNic, const std::string & l_sMode, const std::string & l_sResult, const int32_t & l_iEstablished, const int32_t & l_iFinWait, const int32_t & l_iTimeWait, const int32_t & l_iSocketTotal, const int32_t & l_iSocketChecked, const std::string & l_sSocketResult )
    {
        sState = l_sState;
        sVirt = l_sVirt;
        sPeer = l_sPeer;
        sMembers = l_sMembers;
        sLocal = l_sLocal;
        sTcp = l_sTcp;
        sNic = l_sNic;
        sMode = l_sMode;
        sResult = l_sResult;
        iEstablished = l_iEstablished;
        iFinWait = l_iFinWait;
        iTimeWait = l_iTimeWait;
        iSocketTotal = l_iSocketTotal;
        iSocketChecked = l_iSocketChecked;
        sSocketResult = l_sSocketResult;
        
    }
    ::OI::Base::BytesStream& serialize(::OI::Base::BytesStream& os) const override
    {
        os.WritePb(0, sState);
        os.WritePb(1, sVirt);
        os.WritePb(2, sPeer);
        os.WritePb(3, sMembers);
        os.WritePb(4, sLocal);
        os.WritePb(5, sTcp);
        os.WritePb(6, sNic);
        os.WritePb(7, sMode);
        os.WritePb(8, sResult);
        os.WritePb(9, iEstablished);
        os.WritePb(10, iFinWait);
        os.WritePb(11, iTimeWait);
        os.WritePb(12, iSocketTotal);
        os.WritePb(13, iSocketChecked);
        os.WritePb(14, sSocketResult);
        return os;
    }
    ::OI::Base::BytesStream& deserialize(::OI::Base::BytesStream& os) override
    {
        static constexpr std::array<::OI::Base::PbField, 15> fields = {{
            OI_PB_FIELD(ClientView, 0, sState),
            OI_PB_FIELD(ClientView, 1, sVirt),
            OI_PB_FIELD(ClientView, 2, sPeer),
            OI_PB_FIELD(ClientView, 3, sMembers),
            OI_PB_FIELD(ClientView, 4, sLocal),
            OI_PB_FIELD(ClientView, 5, sTcp),
            OI_PB_FIELD(ClientView, 6, sNic),
            OI_PB_FIELD(ClientView, 7, sMode),
            OI_PB_FIELD(ClientView, 8, sResult),
            OI_PB_FIELD(ClientView, 9, iEstablished),
            OI_PB_FIELD(ClientView, 10, iFinWait),
            OI_PB_FIELD(ClientView, 11, iTimeWait),
            OI_PB_FIELD(ClientView, 12, iSocketTotal),
            OI_PB_FIELD(ClientView, 13, iSocketChecked),
            OI_PB_FIELD(ClientView, 14, sSocketResult),
        }};
        std::array<uint8_t, 15> seen{};
        return os.ReadFields(this, fields, seen);
    }
    bool FromJson(const Json::Value& in)
    {
        if (!in.isObject()) return false;
        ClientView decoded(*this);
        if (in.isMember("sState") && !::OI::Rpc::FromJsonValue(in["sState"], decoded.sState)) return false;
        if (in.isMember("sVirt") && !::OI::Rpc::FromJsonValue(in["sVirt"], decoded.sVirt)) return false;
        if (in.isMember("sPeer") && !::OI::Rpc::FromJsonValue(in["sPeer"], decoded.sPeer)) return false;
        if (in.isMember("sMembers") && !::OI::Rpc::FromJsonValue(in["sMembers"], decoded.sMembers)) return false;
        if (in.isMember("sLocal") && !::OI::Rpc::FromJsonValue(in["sLocal"], decoded.sLocal)) return false;
        if (in.isMember("sTcp") && !::OI::Rpc::FromJsonValue(in["sTcp"], decoded.sTcp)) return false;
        if (in.isMember("sNic") && !::OI::Rpc::FromJsonValue(in["sNic"], decoded.sNic)) return false;
        if (in.isMember("sMode") && !::OI::Rpc::FromJsonValue(in["sMode"], decoded.sMode)) return false;
        if (in.isMember("sResult") && !::OI::Rpc::FromJsonValue(in["sResult"], decoded.sResult)) return false;
        if (in.isMember("iEstablished") && !::OI::Rpc::FromJsonValue(in["iEstablished"], decoded.iEstablished)) return false;
        if (in.isMember("iFinWait") && !::OI::Rpc::FromJsonValue(in["iFinWait"], decoded.iFinWait)) return false;
        if (in.isMember("iTimeWait") && !::OI::Rpc::FromJsonValue(in["iTimeWait"], decoded.iTimeWait)) return false;
        if (in.isMember("iSocketTotal") && !::OI::Rpc::FromJsonValue(in["iSocketTotal"], decoded.iSocketTotal)) return false;
        if (in.isMember("iSocketChecked") && !::OI::Rpc::FromJsonValue(in["iSocketChecked"], decoded.iSocketChecked)) return false;
        if (in.isMember("sSocketResult") && !::OI::Rpc::FromJsonValue(in["sSocketResult"], decoded.sSocketResult)) return false;
        *this = std::move(decoded);
        return true;
    }
    bool FromJson(const std::string& text)
    {
        Json::CharReaderBuilder builder;
        Json::Value root;
        std::string errs;
        const std::unique_ptr<Json::CharReader> reader(builder.newCharReader());
        const char* begin = text.data();
        if (!reader->parse(begin, begin + text.size(), &root, &errs)) return false;
        return FromJson(root);
    }
    void ToJson(Json::Value& out) const
    {
        out = Json::Value(Json::objectValue);
        ::OI::Rpc::ToJsonValue(out["sState"], sState);
        ::OI::Rpc::ToJsonValue(out["sVirt"], sVirt);
        ::OI::Rpc::ToJsonValue(out["sPeer"], sPeer);
        ::OI::Rpc::ToJsonValue(out["sMembers"], sMembers);
        ::OI::Rpc::ToJsonValue(out["sLocal"], sLocal);
        ::OI::Rpc::ToJsonValue(out["sTcp"], sTcp);
        ::OI::Rpc::ToJsonValue(out["sNic"], sNic);
        ::OI::Rpc::ToJsonValue(out["sMode"], sMode);
        ::OI::Rpc::ToJsonValue(out["sResult"], sResult);
        ::OI::Rpc::ToJsonValue(out["iEstablished"], iEstablished);
        ::OI::Rpc::ToJsonValue(out["iFinWait"], iFinWait);
        ::OI::Rpc::ToJsonValue(out["iTimeWait"], iTimeWait);
        ::OI::Rpc::ToJsonValue(out["iSocketTotal"], iSocketTotal);
        ::OI::Rpc::ToJsonValue(out["iSocketChecked"], iSocketChecked);
        ::OI::Rpc::ToJsonValue(out["sSocketResult"], sSocketResult);
    }
    std::string ToJson() const
    {
        Json::Value out;
        ToJson(out);
        Json::StreamWriterBuilder builder;
        builder["indentation"] = "";
        return Json::writeString(builder, out);
    }
};
}}
