//
// CScsi_Format_Status_Log.cpp  Format Status log page reports information about the most recent eReturnValues::SUCCESSful format operation
// Do NOT modify or remove this copyright and license
//
// Copyright (c) 2014 - 2026 Seagate Technology LLC and/or its Affiliates
//
// This software is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// ******************************************************************************************

// \file CScsi_Format_Status_Log.cpp  Format Status log page reports information about the most recent eReturnValues::SUCCESSful format operation
//
#include "CScsi_Format_Status_Log.h"

using namespace opensea_parser;
//-----------------------------------------------------------------------------
//
//! \fn CScsiFormatStatusLog()
//
//! \brief
//!   Description: Default Class constructor 
//
//  Entry:
// \param 
//
//  Exit:
//!   \return 
//
//---------------------------------------------------------------------------
CScsiFormatStatusLog::CScsiFormatStatusLog()
    : v_Buff()
    , m_FormatName("Format Status Log")
    , m_FormatStatus(eReturnValues::IN_PROGRESS)
    , m_PageLength(0)
    , m_bufferLength()
    , m_Value(0)
    , m_Format()
    , m_FormatDataOutParamValue()
{
    if (eVerbosityLevels::VERBOSITY_COMMAND_VERBOSE <= g_verbosity)
    {
        printf("%s \n", m_FormatName.c_str());
    }
}
//-----------------------------------------------------------------------------
//
//! \fn CScsiFormatStatusLog()
//
//! \brief
//!   Description: Class constructor for the Cache Statistics
//
//  Entry:
//! \param buffer = holds the buffer information
//! \param bufferSize - Full size of the buffer 
//! \param pageLength - the size of the page for the parameter header
//
//  Exit:
//
//---------------------------------------------------------------------------
CScsiFormatStatusLog::CScsiFormatStatusLog(uint8_t * buffer, size_t bufferSize, uint16_t pageLength)
    : v_Buff()
    , m_FormatName("Format Status Log")
    , m_FormatStatus(eReturnValues::IN_PROGRESS)
    , m_PageLength(pageLength)
    , m_bufferLength(bufferSize)
    , m_Value(0)
    , m_Format()
    , m_FormatDataOutParamValue()
{
    if (eVerbosityLevels::VERBOSITY_COMMAND_VERBOSE <= g_verbosity)
    {
        printf("%s \n", m_FormatName.c_str());
    }
    if (buffer != M_NULLPTR)
    {
        v_Buff.resize(pageLength);  // Resize vector before copying!
        safe_memmove(v_Buff.data(), pageLength, buffer, pageLength);
    }
    else
    {
        m_FormatStatus = eReturnValues::FAILURE;
    }
    if (v_Buff.size() != 0)                           // if the buffer is null then exit something did not go right
    {
        m_FormatStatus = eReturnValues::IN_PROGRESS;
    }
    else
    {
        m_FormatStatus = eReturnValues::FAILURE;
    }

}

//-----------------------------------------------------------------------------
//
//! \fn CScsiFormatStatusLog
//
//! \brief
//!   Description: Class deconstructor 
//
//  Entry:
//! \param 
//
//  Exit:
//!   \return 
//
//---------------------------------------------------------------------------
CScsiFormatStatusLog::~CScsiFormatStatusLog()
{

}
//-----------------------------------------------------------------------------
//
//! \fn get_Format_Parameter_Code_Description
//
//! \brief
//!   Description: parser out the value information
//
//  Entry:
//! \param formatData - string to give the value string into
//
//  Exit:
//!   \return void
//
//---------------------------------------------------------------------------
void CScsiFormatStatusLog::get_Format_Parameter_Code_Description(std::string *valueData)
{
    switch (m_Format->paramCode)
    {
    case 0x0000:
    {
        valueData->assign("Format Data Out count");
        break;
    }
    case 0x0001:
    {
        valueData->assign("Grown Defects During Certification count");
        break;
    }
    case 0x0002:
    {
        valueData->assign("Total Blocks Reassigned During Format count");
        break;
    }
    case 0x0003:
    {
        valueData->assign("Total New Blocks Reassigned count");
        break;
    }
    case 0x0004:
    {
        valueData->assign("Power On Minutes Since Format count");
        break;
    }
    default:
    {
        std::ostringstream temp;
        temp << "Vendor Specific 0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(4) << m_Format->paramCode;
        valueData->assign(temp.str());
        break;
    }
    }
}
//-----------------------------------------------------------------------------
//
//! \fn process_Format_Status_Data
//
//! \brief
//!   Description: parser out the data for a Format Status
//
//  Entry:
//! \param eventData - Json node that parsed cache data will be added to
//
//  Exit:
//!   \return none
//
//---------------------------------------------------------------------------
void CScsiFormatStatusLog::process_Format_Status_Data(JSONNODE *formatData)
{
    std::string myHeader;

#if defined _DEBUG
    printf("Format Status Log\n");
#endif

    get_Format_Parameter_Code_Description(&myHeader);
    JSONNODE *formatInfo = json_new(JSON_NODE);
    json_set_name(formatInfo, myHeader.c_str());

    std::ostringstream temp;
    temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(4) << m_Format->paramCode;
    json_push_back(formatInfo, json_new_a("Parameter Code", temp.str().c_str()));
    temp.str("");temp.clear();
    temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << static_cast<uint16_t>(m_Format->paramControlByte);
    json_push_back(formatInfo, json_new_a("Control Byte ", temp.str().c_str()));
    temp.str("");temp.clear();
    temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << static_cast<uint16_t>(m_Format->paramLength);
    json_push_back(formatInfo, json_new_a("Length ", temp.str().c_str()));
    if (m_Format->paramLength == 8 || m_Value > UINT32_MAX)
    {
        set_json_64bit(formatInfo, "Value", m_Value, true);
    }
    else
    {
        if (M_GETBITRANGE(m_Value, 33, 15) == 0)
        {
            json_push_back(formatInfo, json_new_i("Value", static_cast<uint32_t>(m_Value)));
        }
        else
        {
            temp.str("");temp.clear();
            temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(8) << m_Value;
            json_push_back(formatInfo, json_new_a("Value", temp.str().c_str()));
        }
    }
    json_push_back(formatData, formatInfo);
}
//-----------------------------------------------------------------------------
//
//! \fn process_Format_Status_Data_Variable_Length
//
//! \brief
//!   Description: parser out the data for a format status for param with variable length
//
//  Entry:
//! \param eventData - Json node that parsed cache data will be added to
//
//  Exit:
//!   \return none
//
//---------------------------------------------------------------------------
void CScsiFormatStatusLog::process_Format_Status_Data_Variable_Length(JSONNODE * formatData)
{
    std::string myHeader;

#if defined _DEBUG
    printf("Format Status Log  \n");
#endif
    get_Format_Parameter_Code_Description(&myHeader);
    JSONNODE *formatInfo = json_new(JSON_NODE);
    json_set_name(formatInfo, myHeader.c_str());

    std::ostringstream temp;
    temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(4) << m_Format->paramCode;
    json_push_back(formatInfo, json_new_a("Format Status Parameter Code", temp.str().c_str()));
    temp.str("");temp.clear();
    temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << static_cast<uint16_t>(m_Format->paramControlByte);
    json_push_back(formatInfo, json_new_a("Format Status Control Byte ", temp.str().c_str()));
    temp.str("");temp.clear();
    temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << static_cast<uint16_t>(m_Format->paramLength);
    json_push_back(formatInfo, json_new_a("Format Status Length ", temp.str().c_str()));

    uint8_t lineNumber = 0;
    uint8_t offset = 0;
    for (uint8_t outer = 0; outer < m_Format->paramLength - 1; )
    {
        temp.str("");temp.clear();
        temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << static_cast<uint16_t>(lineNumber);

        std::ostringstream innerMsg;
        innerMsg << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << static_cast<uint16_t>(m_FormatDataOutParamValue[offset++]);
        // inner loop for creating a single ling of the buffer data
        for (uint8_t inner = 1; inner < 16 && offset < m_Format->paramLength - 1; inner++)
        {
            innerMsg << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(2) << static_cast<uint16_t>(m_FormatDataOutParamValue[offset]);
            if (inner % 4 == 0)
            {
                innerMsg << " ";
            }
            offset++;
        }
        // push the line to the json node
        json_push_back(formatInfo, json_new_a(temp.str().c_str(), innerMsg.str().c_str()));
        outer = offset;
        lineNumber = outer;
    }
    json_push_back(formatData, formatInfo);
}
//-----------------------------------------------------------------------------
//
//! \fn get_Format_Status_Data
//
//! \brief
//   Description: Parses and processes SCSI Format Status Log page data into JSON format.
// This function parses the Format Status Log(Log Page 08h) from the internal
//  buffer(`v_Buff`) and converts the extracted parameter data into a JSON
//    representation appended to the supplied master JSON node.
//   
//   The function iterates through all log parameters, validates buffer bounds,
//   extracts parameter values based on their length, and dispatches the parsed
//   data to the appropriate processing helper :
//  -`process_Format_Status_Data()`
//  -`process_Format_Status_Data_Variable_Length()`
// 
//  Supported fixed parameter lengths are :
//  -1 byte
//  -2 bytes
//  -4 bytes
//  -8 bytes
// 
// Variable - length parameter data is handled when :
// -`paramCode == 0x0000`
//  -`paramLength > 8`
// 
//! \param[in, out] masterData- Pointer to the parent JSON node that receives the generated
// "Format Status Log 08h" child node.
//
//! \return eReturnValues
// -`SUCCESS`          : Log page successfully parsed and added to JSON output.
// -`BAD_PARAMETER` : Invalid buffer boundaries, unsupported parameter
// length, or malformed log page data encountered.
// -`MEMORY_FAILURE` : Internal buffer is empty or unavailable.
// -`IN_PROGRESS` : Initial default state before processing completes.
//
//! \note
//  The function assumes that :
// -`v_Buff` contains valid SCSI log page data.
//  -`m_PageLength` and `m_bufferLength` are initialized correctly.
//  -Multi - byte values are stored in big - endian byte order.
// 
//! \warning
// The function performs direct reinterpret casts into internal buffer memory.
// Buffer contents and alignment must remain valid for the duration of parsing.
//---------------------------------------------------------------------------
eReturnValues CScsiFormatStatusLog::get_Format_Status_Data(JSONNODE *masterData)
{
    eReturnValues retStatus = eReturnValues::IN_PROGRESS;

    if (v_Buff.size() != 0)
    {
        JSONNODE *pageInfo = json_new(JSON_NODE);
        json_set_name(pageInfo, "Format Status Log 08h");

        for (size_t offset = 0; offset < m_PageLength; )
        {
            if (offset < m_bufferLength && offset < UINT16_MAX)
            {
                m_Format = reinterpret_cast<sFormatParams*>(&v_Buff.at(offset));
                offset += sizeof(sFormatParams);
                byte_Swap_16(&m_Format->paramCode);
                if (m_Format->paramCode == UINT8_C(0x0000) && (m_Format->paramLength > 8))
                {
                    if ((offset + m_Format->paramLength) < m_bufferLength)
                    {
                        m_FormatDataOutParamValue = (reinterpret_cast<uint8_t*>(&v_Buff.at(offset)));
                        offset += m_Format->paramLength;
                        process_Format_Status_Data_Variable_Length(pageInfo);
                    }
                    else
                    {
                        // return bad parameter
                        return eReturnValues::BAD_PARAMETER;
                    }
                }
                else
                {
                    switch (m_Format->paramLength)
                    {
                        case 1:
                        {
                            if ((offset + m_Format->paramLength) < m_bufferLength)
                            {
                                m_Value = v_Buff.at(offset);
                                offset += m_Format->paramLength;
                            }
                            else
                            {
                                // return bad parameter
                                return eReturnValues::BAD_PARAMETER;
                            }
                            break;
                        }
                        case 2:
                        {
                            if ((offset + m_Format->paramLength) < m_bufferLength)
                            {
                                m_Value = M_BytesTo2ByteValue(v_Buff.at(offset), v_Buff.at(offset + 1));
                                offset += m_Format->paramLength;
                            }
                            else
                            {
                                // return bad parameter
                                return eReturnValues::BAD_PARAMETER;
                            }
                            break;
                        }
                        case 4:
                        {
                            if ((offset + m_Format->paramLength) < m_bufferLength)
                            {
                                m_Value = M_BytesTo4ByteValue(v_Buff.at(offset), v_Buff.at(offset + 1), v_Buff.at(offset + 2), v_Buff.at(offset + 3));
                                offset += m_Format->paramLength;
                            }
                            else
                            {
                                // return bad parameter
                                return eReturnValues::BAD_PARAMETER;
                            }
                            break;
                        }
                        case 8:
                        {
                            if ((offset + m_Format->paramLength) < m_bufferLength)
                            {
                                m_Value = M_BytesTo8ByteValue(v_Buff.at(offset), v_Buff.at(offset + 1), v_Buff.at(offset + 2), v_Buff.at(offset + 3), v_Buff.at(offset + 4), v_Buff.at(offset + 5), v_Buff.at(offset + 6), v_Buff.at(offset + 7));
                                offset += m_Format->paramLength;
                            }
                            else
                            {
                                // return bad parameter
                                return eReturnValues::BAD_PARAMETER;
                            }
                            break;
                        }
                        default:
                        {
                            // return bad parameter
                            return eReturnValues::BAD_PARAMETER;
                        }
                    }
                    process_Format_Status_Data(pageInfo);
                }
            }
            else
            {
                // return bad parameter
                return eReturnValues::BAD_PARAMETER;
            }
        }

        json_push_back(masterData, pageInfo);
        retStatus = eReturnValues::SUCCESS;
    }
    else
    {
        // return memory failure
        retStatus = eReturnValues::MEMORY_FAILURE;
    }
    return retStatus;
}