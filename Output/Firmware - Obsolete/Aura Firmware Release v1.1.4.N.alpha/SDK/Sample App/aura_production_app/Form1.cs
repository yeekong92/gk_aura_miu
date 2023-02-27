using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Data;
using System.Drawing;
using System.Linq;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Forms;
using GKMAuraCommLtd;
using static GKMAuraCommLtd.AuraAPI;

namespace aura_production_app
{
    public partial class Form1 : Form
    {
        private enum Status
        {
            ERROR,
            SUCCESS,
            BUSY
        }

        AuraProductionAPI mAuraProductionApi;
        AuraProductionAPI.ManufacturingInfo mManufacturingInfo;
        AuraProductionAPI.HardwareInfo mHardwareInfo;
        AuraProductionAPI.NbiotInfo mNbiotInfo;

        public Form1()
        {
            InitializeComponent();
            mAuraProductionApi = new AuraProductionAPI();
        }
        private void DisplayStatus(Status status, string message)
        {
            lStatus.Text = " ";
            lStatus.Refresh();

            switch(status)
            {
                case Status.ERROR:
                    lStatus.BackColor = Color.Salmon;
                    lStatus.Text = "ERROR: " + message;
                    break;
                case Status.SUCCESS:
                    lStatus.BackColor = Color.Aquamarine;
                    lStatus.Text = "SUCCESSFUL: " + message;
                    break;
                case Status.BUSY:
                    lStatus.BackColor = Color.LightYellow;
                    lStatus.Text = "BUSY: " + message;
                    break;
            }

            lStatus.Refresh();

            return;
        }

        private void bMfcInfoRead_Click(object sender, EventArgs e)
        {
            try
            {
                mManufacturingInfo = mAuraProductionApi.GetManufacturingInfo();

                tbMfcInfoMfcDate.Text = mManufacturingInfo.ManufacturingDate.ToString();
                tbMfcInfoName.Text = mManufacturingInfo.Name.ToString();
                tbMfcInfoSerialNumber.Text = mManufacturingInfo.SerialNumber.ToString();
                tbMfcInfoMeterSN.Text = mManufacturingInfo.MeterSN.ToString();
                tbMfcInfoUID.Text = mManufacturingInfo.UID.ToString();
                cbMfcInfoPulserType.Text = mManufacturingInfo.PulserType.ToString();
                tbMfcInfoLiterPerPulse.Text = mManufacturingInfo.LiterPerPulse.ToString();
                this.Refresh();
            }
            catch(Exception ex)
            {
                DisplayStatus(Status.ERROR, ex.Message);
            }
        }

        private void bMfcInfoWrite_Click(object sender, EventArgs e)
        {
            try
            {
                mManufacturingInfo.ManufacturingDate = tbMfcInfoMfcDate.Text;
                mManufacturingInfo.Name = tbMfcInfoName.Text;
                mManufacturingInfo.SerialNumber = tbMfcInfoSerialNumber.Text;
                mManufacturingInfo.MeterSN = tbMfcInfoMeterSN.Text;
                mManufacturingInfo.UID = tbMfcInfoUID.Text;
                mManufacturingInfo.PulserType = (PULSERType)cbMfcInfoPulserType.SelectedIndex;
                mManufacturingInfo.LiterPerPulse = float.Parse(tbMfcInfoLiterPerPulse.Text);

                mAuraProductionApi.SetManufacturingInfo(mManufacturingInfo);
            }
            catch (Exception ex)
            {
                DisplayStatus(Status.ERROR, ex.Message);
            }
        }

        private void bHwInfoRead_Click(object sender, EventArgs e)
        {
            try
            {
                mHardwareInfo = mAuraProductionApi.GetHardwareInfo();

                tbHwInfoFirmwareVersion.Text = mHardwareInfo.FirmwareVersion.ToString();
                tbHwInfoHardwareVersion.Text = mHardwareInfo.HardwareVersion.ToString();
                tbHwInfoMagnetometerCount.Text = mHardwareInfo.MagnetometerCount.ToString();
                tbHwInfoTamperCount.Text = mHardwareInfo.TamperCount.ToString();
                tbHwInfoReedSwitchCount.Text = mHardwareInfo.ReedSwitchCount.ToString();
                tbHwInfoTiltCount.Text = mHardwareInfo.TiltCount.ToString();
                tbHwInfoMCUVoltage.Text = mHardwareInfo.MCUVoltage.ToString();
                tbHwInfoMCUTemperature.Text = mHardwareInfo.MCUTemperature.ToString();
                tbHwInfoBatteryVoltage.Text = mHardwareInfo.BatteryVoltage.ToString();
                tbHwInfoAverageCurrent.Text = mHardwareInfo.AverageCurrent.ToString();
                tbHwInfoPulseCount.Text = mHardwareInfo.PulseCount.ToString();
                this.Refresh();
            }
            catch (Exception ex)
            {
                DisplayStatus(Status.ERROR, ex.Message);
            }
        }

        private void bHwInfoClear_Click(object sender, EventArgs e)
        {
            try
            {
                mAuraProductionApi.ClearHardwareInfo();
                bHwInfoRead_Click(null, null);
            }
            catch (Exception ex)
            {
                DisplayStatus(Status.ERROR, ex.Message);
            }

        }
        private void bNbiotInfoRead_Click(object sender, EventArgs e)
        {
            try
            {
                mNbiotInfo = mAuraProductionApi.GetNbiotInfo();

                tbNbiotInfoIMEI.Text = mNbiotInfo.IMEI.ToString();
                tbNbiotInfoIMSI.Text = mNbiotInfo.IMSI.ToString();
                tbNbiotInfoICCID.Text = mNbiotInfo.ICCID.ToString();
                tbNbiotInfoPDPAddress.Text = mNbiotInfo.PDPAddress.ToString();
                this.Refresh();
            }
            catch (Exception ex)
            {
                DisplayStatus(Status.ERROR, ex.Message);
            }
        }
    }
}
