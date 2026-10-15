// Copyright 1998-2019 Epic Games, Inc. All Rights Reserved.

using System;
using System.Collections.Generic;
using System.Globalization;
using AutomationTool;
using Gauntlet;


namespace UnrealGame
{

	public class HorizonTweenDemoTestConfig : UnrealTestConfiguration
	{
		/// <summary>
		/// Map to use
		/// </summary>

		
		[AutoParam]
		public string AdditionalCommandLine = "";
		[AutoParam]
		public string AdditionalCommandLine2 = "-d3d12";
		

        /// <summary>
        /// Applies these options to the provided app config
        /// </summary>
        /// <param name="AppConfig"></param>
        public override void ApplyToConfig(UnrealAppConfig AppConfig, UnrealSessionRole ConfigRole, IEnumerable<UnrealSessionRole> OtherRoles)
		{
			base.ApplyToConfig(AppConfig, ConfigRole, OtherRoles);

			AppConfig.CommandLine += " -FORCELOGFLUSH";
			AppConfig.CommandLine += " " + AdditionalCommandLine;
			AppConfig.CommandLine += " " + AdditionalCommandLine2;
			
	
		}
	}
	public class HorizonTweenDemoTest : UnrealTestNode<HorizonTweenDemoTestConfig>
	{
		private static int GetAutomationBudgetSeconds()
		{
			string RawTimeout = Environment.GetEnvironmentVariable("KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS");
			if (string.IsNullOrEmpty(RawTimeout))
			{
				return 300;
			}
			if (!int.TryParse(RawTimeout, NumberStyles.None, CultureInfo.InvariantCulture, out int TimeoutSeconds) ||
				TimeoutSeconds < 1 || TimeoutSeconds > 3600)
			{
				throw new AutomationException("Invalid Gauntlet suite timeout; expected an integer from 1 to 3600 seconds.");
			}
			return TimeoutSeconds;
		}

		public HorizonTweenDemoTest(UnrealTestContext InContext) : base(InContext)
		{
		}

		public override HorizonTweenDemoTestConfig GetConfiguration()
		{
			// just need a single client
			HorizonTweenDemoTestConfig Config = base.GetConfiguration();
			Config.MaxDuration = GetAutomationBudgetSeconds();
			int ClientCount = Context.TestParams.ParseValue("numclients", 1);
			bool WithServer = Context.TestParams.ParseParam("server");

			if (ClientCount > 0)
			{
				Config.RequireRoles(UnrealTargetRole.Client, ClientCount);
			}

			if (WithServer)
			{
				Config.RequireRoles(UnrealTargetRole.Server, 1);
			}

			UnrealTestRole ClientRole = Config.RequireRole(UnrealTargetRole.Client);

			return Config;
		}

	}

}
