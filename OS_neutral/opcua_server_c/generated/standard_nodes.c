/*
 * The standard nodes, taken from Opc.Ua.NodeSet2.xml of the OPC Foundation - do not edit.
 *
 * Copyright (c) 2005-2026, OPC Federation AISBL, All rights reserved.
 *
 * OPC Foundation MIT License 1.00
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following
 * conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 *
 * The complete license agreement can be found here:
 * http://opcfoundation.org/License/MIT/1.00/
 */
#include "device.h"
#include "nodes.h"
#include "server.h"

const NODE_T standardNodes[] = {
    { .id = 84U, .class_ = CLASS_OBJECT, .name = "Root", .definition = 61U },
    { .id = 85U, .parent = 84U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "Objects", .definition = 61U },
    { .id = 86U, .parent = 84U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "Types", .definition = 61U },
    { .id = 87U, .parent = 84U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "Views", .definition = 61U },
    { .id = 88U, .parent = 86U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "ObjectTypes", .definition = 61U },
    { .id = 89U, .parent = 86U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "VariableTypes", .definition = 61U },
    { .id = 90U, .parent = 86U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "DataTypes", .definition = 61U },
    { .id = 91U, .parent = 86U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "ReferenceTypes", .definition = 61U },
    { .id = 31U, .parent = 91U, .reference = 35U, .class_ = CLASS_REFERENCE_TYPE, .name = "References", .abstract_ = true, .symmetric = true },
    { .id = 32U, .parent = 31U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "NonHierarchicalReferences", .abstract_ = true, .symmetric = true },
    { .id = 33U, .parent = 31U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "HierarchicalReferences", .abstract_ = true, .inverse = "InverseHierarchicalReferences" },
    { .id = 34U, .parent = 33U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "HasChild", .abstract_ = true, .inverse = "ChildOf" },
    { .id = 35U, .parent = 33U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "Organizes", .inverse = "OrganizedBy" },
    { .id = 40U, .parent = 32U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "HasTypeDefinition", .inverse = "TypeDefinitionOf" },
    { .id = 44U, .parent = 34U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "Aggregates", .abstract_ = true, .inverse = "AggregatedBy" },
    { .id = 45U, .parent = 34U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "HasSubtype", .inverse = "SubtypeOf" },
    { .id = 46U, .parent = 44U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "HasProperty", .inverse = "PropertyOf" },
    { .id = 47U, .parent = 44U, .reference = 45U, .class_ = CLASS_REFERENCE_TYPE, .name = "HasComponent", .inverse = "ComponentOf" },
    { .id = 58U, .parent = 88U, .reference = 35U, .class_ = CLASS_OBJECT_TYPE, .name = "BaseObjectType" },
    { .id = 61U, .parent = 58U, .reference = 45U, .class_ = CLASS_OBJECT_TYPE, .name = "FolderType" },
    { .id = 2004U, .parent = 58U, .reference = 45U, .class_ = CLASS_OBJECT_TYPE, .name = "ServerType" },
    { .id = 2013U, .parent = 58U, .reference = 45U, .class_ = CLASS_OBJECT_TYPE, .name = "ServerCapabilitiesType" },
    { .id = 2033U, .parent = 58U, .reference = 45U, .class_ = CLASS_OBJECT_TYPE, .name = "VendorServerInfoType" },
    { .id = 2034U, .parent = 58U, .reference = 45U, .class_ = CLASS_OBJECT_TYPE, .name = "ServerRedundancyType" },
    { .id = 11564U, .parent = 61U, .reference = 45U, .class_ = CLASS_OBJECT_TYPE, .name = "OperationLimitsType" },
    { .id = 62U, .parent = 89U, .reference = 35U, .class_ = CLASS_VARIABLE_TYPE, .name = "BaseVariableType", .abstract_ = true },
    { .id = 63U, .parent = 62U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "BaseDataVariableType" },
    { .id = 68U, .parent = 62U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "PropertyType" },
    { .id = 2137U, .parent = 63U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "ServerVendorCapabilityType", .abstract_ = true },
    { .id = 2138U, .parent = 63U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "ServerStatusType" },
    { .id = 3051U, .parent = 63U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "BuildInfoType" },
    { .id = 2365U, .parent = 63U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "DataItemType" },
    { .id = 15318U, .parent = 2365U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "BaseAnalogType" },
    { .id = 2368U, .parent = 15318U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "AnalogItemType" },
    { .id = 17497U, .parent = 15318U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "AnalogUnitType" },
    { .id = 17570U, .parent = 2368U, .reference = 45U, .class_ = CLASS_VARIABLE_TYPE, .name = "AnalogUnitRangeType" },
    { .id = 24U, .parent = 90U, .reference = 35U, .class_ = CLASS_DATA_TYPE, .name = "BaseDataType", .abstract_ = true },
    { .id = 1U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Boolean" },
    { .id = 12U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "String" },
    { .id = 13U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "DateTime" },
    { .id = 17U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "NodeId" },
    { .id = 20U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "QualifiedName" },
    { .id = 21U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "LocalizedText" },
    { .id = 22U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Structure", .abstract_ = true },
    { .id = 26U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Number", .abstract_ = true },
    { .id = 27U, .parent = 26U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Integer", .abstract_ = true },
    { .id = 28U, .parent = 26U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "UInteger", .abstract_ = true },
    { .id = 29U, .parent = 24U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Enumeration", .abstract_ = true },
    { .id = 2U, .parent = 27U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "SByte" },
    { .id = 3U, .parent = 28U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Byte" },
    { .id = 4U, .parent = 27U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Int16" },
    { .id = 5U, .parent = 28U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "UInt16" },
    { .id = 6U, .parent = 27U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Int32" },
    { .id = 7U, .parent = 28U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "UInt32" },
    { .id = 8U, .parent = 27U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Int64" },
    { .id = 9U, .parent = 28U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "UInt64" },
    { .id = 10U, .parent = 26U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Float" },
    { .id = 11U, .parent = 26U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Double" },
    { .id = 290U, .parent = 11U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Duration" },
    { .id = 294U, .parent = 13U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "UtcTime" },
    { .id = 295U, .parent = 12U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "LocaleId" },
    { .id = 338U, .parent = 22U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "BuildInfo" },
    { .id = 344U, .parent = 22U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "SignedSoftwareCertificate" },
    { .id = 851U, .parent = 29U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "RedundancySupport" },
    { .id = 852U, .parent = 29U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "ServerState" },
    { .id = 862U, .parent = 22U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "ServerStatusDataType" },
    { .id = 884U, .parent = 22U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "Range" },
    { .id = 887U, .parent = 22U, .reference = 45U, .class_ = CLASS_DATA_TYPE, .name = "EUInformation" },
    { .id = 2253U, .parent = 85U, .reference = 35U, .class_ = CLASS_OBJECT, .name = "Server", .definition = 2004U },
    { .id = 2268U, .parent = 2253U, .reference = 47U, .class_ = CLASS_OBJECT, .name = "ServerCapabilities", .definition = 2013U },
    { .id = 11704U, .parent = 2268U, .reference = 47U, .class_ = CLASS_OBJECT, .name = "OperationLimits", .definition = 11564U },
    { .id = 2295U, .parent = 2253U, .reference = 47U, .class_ = CLASS_OBJECT, .name = "VendorServerInfo", .definition = 2033U },
    { .id = 2296U, .parent = 2253U, .reference = 47U, .class_ = CLASS_OBJECT, .name = "ServerRedundancy", .definition = 2034U },
    { .id = 2996U, .parent = 2268U, .reference = 47U, .class_ = CLASS_OBJECT, .name = "ModellingRules", .definition = 61U },
    { .id = 2997U, .parent = 2268U, .reference = 47U, .class_ = CLASS_OBJECT, .name = "AggregateFunctions", .definition = 61U },
    { .id = 2254U, .parent = 2253U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "ServerArray", .definition = 68U, .type = TYPE_STRING, .dataType = 12U, .value.texts = server.serverUris, .array = true, .count = 1U },
    { .id = 2255U, .parent = 2253U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "NamespaceArray", .definition = 68U, .type = TYPE_STRING, .dataType = 12U, .value.texts = server.namespaces, .array = true, .count = 3U },
    { .id = 2256U, .parent = 2253U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "ServerStatus", .definition = 2138U, .type = TYPE_STRUCTURE, .dataType = 862U, .value.write = putServerStatus },
    { .id = 2257U, .parent = 2256U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "StartTime", .definition = 63U, .type = TYPE_DATETIME, .dataType = 294U, .value.u64 = &server.startTime },
    { .id = 2258U, .parent = 2256U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "CurrentTime", .definition = 63U, .type = TYPE_DATETIME, .dataType = 294U, .value.u64 = &server.currentTime },
    { .id = 2259U, .parent = 2256U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "State", .definition = 63U, .type = TYPE_INT32, .dataType = 852U, .value.i32 = &server.state },
    { .id = 2260U, .parent = 2256U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "BuildInfo", .definition = 3051U, .type = TYPE_STRUCTURE, .dataType = 338U, .value.write = putBuildInfo },
    { .id = 2261U, .parent = 2260U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "ProductName", .definition = 63U, .type = TYPE_STRING, .dataType = 12U, .value.text = APPLICATION_NAME },
    { .id = 2262U, .parent = 2260U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "ProductUri", .definition = 63U, .type = TYPE_STRING, .dataType = 12U, .value.text = PRODUCT_URI },
    { .id = 2263U, .parent = 2260U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "ManufacturerName", .definition = 63U, .type = TYPE_STRING, .dataType = 12U, .value.text = MANUFACTURER },
    { .id = 2264U, .parent = 2260U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "SoftwareVersion", .definition = 63U, .type = TYPE_STRING, .dataType = 12U, .value.text = SOFTWARE_VERSION },
    { .id = 2265U, .parent = 2260U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "BuildNumber", .definition = 63U, .type = TYPE_STRING, .dataType = 12U, .value.text = "" },
    { .id = 2266U, .parent = 2260U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "BuildDate", .definition = 63U, .type = TYPE_DATETIME, .dataType = 294U, .value.u64 = &server.buildDate },
    { .id = 2267U, .parent = 2253U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "ServiceLevel", .definition = 68U, .type = TYPE_BYTE, .dataType = 3U, .value.u8 = &server.serviceLevel },
    { .id = 2269U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "ServerProfileArray", .definition = 68U, .type = TYPE_STRING, .dataType = 12U, .value.texts = NULL, .array = true, .count = 0U },
    { .id = 2271U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "LocaleIdArray", .definition = 68U, .type = TYPE_STRING, .dataType = 295U, .value.texts = server.locales, .array = true, .count = 1U },
    { .id = 2272U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MinSupportedSampleRate", .definition = 68U, .type = TYPE_DOUBLE, .dataType = 290U, .value.f64 = &server.sampleRate },
    { .id = 2735U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxBrowseContinuationPoints", .definition = 68U, .type = TYPE_UINT16, .dataType = 5U, .value.u16 = &server.browsePoints },
    { .id = 2736U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxQueryContinuationPoints", .definition = 68U, .type = TYPE_UINT16, .dataType = 5U, .value.u16 = &server.noPoints },
    { .id = 2737U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxHistoryContinuationPoints", .definition = 68U, .type = TYPE_UINT16, .dataType = 5U, .value.u16 = &server.noPoints },
    { .id = 2992U, .parent = 2256U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "SecondsTillShutdown", .definition = 63U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.secondsTillShutdown },
    { .id = 2993U, .parent = 2256U, .reference = 47U, .class_ = CLASS_VARIABLE, .name = "ShutdownReason", .definition = 63U, .type = TYPE_LOCALIZED_TEXT, .dataType = 21U, .value.text = "" },
    { .id = 2994U, .parent = 2253U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "Auditing", .definition = 68U, .type = TYPE_BOOLEAN, .dataType = 1U, .value.boolean = &server.auditing },
    { .id = 3704U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "SoftwareCertificates", .definition = 68U, .type = TYPE_STRUCTURE, .dataType = 344U, .value.write = NULL, .array = true, .count = 0U },
    { .id = 3709U, .parent = 2296U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "RedundancySupport", .definition = 68U, .type = TYPE_INT32, .dataType = 851U, .value.i32 = &server.redundancy },
    { .id = 11702U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxArrayLength", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.longest },
    { .id = 11703U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxStringLength", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.longest },
    { .id = 11705U, .parent = 11704U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxNodesPerRead", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.readMax },
    { .id = 11707U, .parent = 11704U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxNodesPerWrite", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.writeMax },
    { .id = 11710U, .parent = 11704U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxNodesPerBrowse", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.browseMax },
    { .id = 11711U, .parent = 11704U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxNodesPerRegisterNodes", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.registerMax },
    { .id = 11712U, .parent = 11704U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxNodesPerTranslateBrowsePathsToNodeIds", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.translateMax },
    { .id = 11714U, .parent = 11704U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxMonitoredItemsPerCall", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.itemMax },
    { .id = 12911U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxByteStringLength", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.longest },
    { .id = 24095U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxSessions", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.sessionMax },
    { .id = 24096U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxSubscriptions", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.subscriptionMax },
    { .id = 24097U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxMonitoredItems", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.itemMax },
    { .id = 24098U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxSubscriptionsPerSession", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.sessionSubscriptionMax },
    { .id = 24101U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "ConformanceUnits", .definition = 68U, .type = TYPE_QUALIFIED_NAME, .dataType = 20U, .value.u8 = NULL, .array = true, .count = 0U },
    { .id = 24104U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxMonitoredItemsPerSubscription", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.itemMax },
    { .id = 31916U, .parent = 2268U, .reference = 46U, .class_ = CLASS_VARIABLE, .name = "MaxMonitoredItemsQueueSize", .definition = 68U, .type = TYPE_UINT32, .dataType = 7U, .value.u32 = &server.queueMax },
};
const uint32_t standardNodeCount = sizeof standardNodes / sizeof standardNodes[0];
