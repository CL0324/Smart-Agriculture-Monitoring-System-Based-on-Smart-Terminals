Page({
    /**
     * 页面数据初始化
     */
    data: {
      temperature: '--', // 温度值
      humidity: '--', // 湿度值
      soilMoisture: '--', // 土壤湿度值
      temperature_time: '--', // 温度更新时间
      humidity_time: '--', // 湿度更新时间
      soil_time: '--', // 土壤湿度更新时间
      th_online: false, // 温湿度终端在线状态
      s_online: false, // 土壤湿度终端在线状态
      coordinator_online: true, // 协调器在线状态
      current_time: '--', // 当前时间
      last_update_time: '--', // 最后更新时间
      is_loading: false, // 加载状态
      manual_loading: false, // 手动刷新加载状态
      auto_refresh: true, // 自动刷新状态
      refresh_interval: 5000 // 刷新间隔(毫秒)
    },

    /**
     * OneNET平台配置
     */
    config: {
      auth_info: "version=2022-05-01&res=userid%2F467904&et=1906954385&method=sha1&sign=SQhVx6QeNmDcqWRZF%2FF5HR0t7ls%3D",
      product_id: "eCBf6866Ij",
      device_name: "ESP8266",
      api_base_url: "https://iot-api.heclouds.com"
    },

    /**
     * 页面加载时执行
     */
    onLoad(options) {
      // 初始获取数据
      this.getDeviceData();
      
      // 设置实时时间更新
      this.updateCurrentTime();
      this.timeInterval = setInterval(() => {
        this.updateCurrentTime();
      }, 1000);
      
      // 设置自动刷新定时器
      this.startAutoRefresh();
    },

    /**
     * 页面卸载时清理
     */
    onUnload() {
      this.stopAutoRefresh();
      if (this.timeInterval) {
        clearInterval(this.timeInterval);
      }
    },

    /**
     * 更新当前时间
     */
    updateCurrentTime() {
      this.setData({
        current_time: this.formatTime(new Date())
      });
    },

    /**
     * 开始自动刷新
     */
    startAutoRefresh() {
      if (this.dataInterval) {
        clearInterval(this.dataInterval);
      }
      
      this.dataInterval = setInterval(() => {
        if (this.data.auto_refresh) {
          this.getDeviceData();
        }
      }, this.data.refresh_interval);
    },

    /**
     * 停止自动刷新
     */
    stopAutoRefresh() {
      if (this.dataInterval) {
        clearInterval(this.dataInterval);
        this.dataInterval = null;
      }
    },

    /**
     * 切换自动刷新状态
     */
    toggleAutoRefresh(e) {
      const autoRefresh = e.detail.value;
      this.setData({
        auto_refresh: autoRefresh
      });
      
      if (autoRefresh) {
        this.startAutoRefresh();
        wx.showToast({
          title: '已开启自动刷新',
          icon: 'success',
          duration: 1500
        });
      } else {
        this.stopAutoRefresh();
        wx.showToast({
          title: '已关闭自动刷新',
          icon: 'success',
          duration: 1500
        });
      }
    },

    /**
     * 手动刷新数据
     */
    manualRefresh() {
      this.setData({ 
        manual_loading: true 
      });
      
      this.getDeviceData();
      
      setTimeout(() => {
        this.setData({ 
          manual_loading: false 
        });
      }, 1000);
    },

    /**
     * 获取设备数据
     */
    getDeviceData() {
      this.setData({ is_loading: true });

      const { api_base_url, product_id, device_name, auth_info } = this.config;
      
      wx.request({
        url: `${api_base_url}/thingmodel/query-device-property?product_id=${product_id}&device_name=${device_name}`,
        method: "GET",
        header: {
          'Authorization': auth_info
        },
        success: (res) => {
          console.log("设备数据请求成功:", res.data);
          
          if (res.data.code === 0 && res.data.data) {
            this.processDeviceData(res.data.data);
          } else {
            this.handleDataError(res.data.msg || '数据获取失败');
          }
        },
        fail: (err) => {
          console.error("数据请求失败:", err);
          this.handleDataError('网络请求失败');
        },
        complete: () => {
          this.setData({ is_loading: false });
        }
      });
    },

    /**
     * 处理设备数据 - 根据实际API响应结构调整
     */
    processDeviceData(data) {
      const currentTime = new Date();
      const currentTimeStr = this.formatTime(currentTime);
      let temperature = '--';
      let humidity = '--';
      let soilMoisture = '--';
      let thOnline = false;
      let sOnline = false;
      
      // 记录各个数据的更新时间
      let tempUpdateTime = 0;
      let humiUpdateTime = 0;
      let soilUpdateTime = 0;

      // 遍历数据，根据实际API标识符提取数据
      data.forEach(item => {
        console.log("处理数据项:", item.identifier, item.value);
        
        const itemTime = parseInt(item.time);
        
        // 温度数据 - 对应 TEMP
        if (item.identifier === 'TEMP') {
          temperature = parseFloat(item.value).toFixed(1);
          tempUpdateTime = itemTime;
          this.setData({ 
            temperature: temperature,
            temperature_time: this.formatTime(new Date(itemTime))
          });
        } 
        // 湿度数据 - 对应 HUMI
        else if (item.identifier === 'HUMI') {
          humidity = parseFloat(item.value).toFixed(1);
          humiUpdateTime = itemTime;
          this.setData({ 
            humidity: humidity,
            humidity_time: this.formatTime(new Date(itemTime))
          });
        }
        // 土壤湿度数据 - 对应 SOIL
        else if (item.identifier === 'SOIL') {
          soilMoisture = parseInt(item.value);
          soilUpdateTime = itemTime;
          this.setData({ 
            soilMoisture: soilMoisture,
            soil_time: this.formatTime(new Date(itemTime))
          });
        }
        // 温湿度终端在线状态 - 对应 TH_online
        else if (item.identifier === 'TH_online') {
          thOnline = item.value === 'true';
        }
        // 土壤湿度终端在线状态 - 对应 S_online
        else if (item.identifier === 'S_online') {
          sOnline = item.value === 'true';
        }
      });

      // 检查协调器在线状态：只要有任意数据在30秒内更新，协调器就在线
      const now = currentTime.getTime();
      const timeThreshold = 30000; // 30秒
      let coordinatorOnline = false;

      // 检查是否有任意数据在30秒内更新
      if ((tempUpdateTime > 0 && now - tempUpdateTime <= timeThreshold) ||
          (humiUpdateTime > 0 && now - humiUpdateTime <= timeThreshold) ||
          (soilUpdateTime > 0 && now - soilUpdateTime <= timeThreshold)) {
        coordinatorOnline = true;
      }

      // 如果协调器掉线，终端节点也显示掉线
      if (!coordinatorOnline) {
        thOnline = false;
        sOnline = false;
      }

      this.setData({
        th_online: thOnline,
        s_online: sOnline,
        coordinator_online: coordinatorOnline,
        last_update_time: currentTimeStr
      });

      console.log(`处理完成 - 温度: ${temperature}°C, 湿度: ${humidity}%, 土壤湿度: ${soilMoisture}%, 协调器在线: ${coordinatorOnline}, 温湿度终端在线: ${thOnline}, 土壤终端在线: ${sOnline}`);
    },

    /**
     * 获取土壤湿度描述
     */
    getSoilDescription(moisture) {
      if (moisture === '--') return '未知';
      const soilValue = parseInt(moisture);
      if (soilValue < 20) return '非常干燥';
      if (soilValue < 40) return '干燥';
      if (soilValue < 60) return '适宜';
      if (soilValue < 80) return '湿润';
      return '过湿';
    },

    /**
     * 处理数据错误
     */
    handleDataError(errorMsg) {
      console.error('数据错误:', errorMsg);
      wx.showToast({
        title: errorMsg,
        icon: 'none',
        duration: 2000
      });
    },

    /**
     * 格式化时间
     */
    formatTime(date) {
      const year = date.getFullYear();
      const month = (date.getMonth() + 1).toString().padStart(2, '0');
      const day = date.getDate().toString().padStart(2, '0');
      const hour = date.getHours().toString().padStart(2, '0');
      const minute = date.getMinutes().toString().padStart(2, '0');
      const second = date.getSeconds().toString().padStart(2, '0');
      
      return `${month}-${day} ${hour}:${minute}:${second}`;
    }
  });